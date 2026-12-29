// DMHelper table viewer (dev/specs/viewer-interaction.md).
// Plays the shared player window over WebRTC (WHEP, forwarded by DMHelper to MediaMTX)
// and sends taps to DMHelper over a WebSocket as 0-1 coordinates over the video frame.
// Viewers can join as one of the campaign's PCs (dev/specs/viewer-identity.md). Text from
// DMHelper (names, PC names) is only ever shown through textContent, never as HTML.
'use strict';

(function () {
  // ---- Constants ----
  const CLIENT_VERSION = 'dmh-viewer-1';
  const PROTOCOL_VERSION = 1;
  const VIDEO_RETRY_MS = 2000;            // the same pause as MediaMTX's own page
  const VIDEO_START_FALLBACK_MS = 3000;   // start video even if the WebSocket is slow
  const ICE_GATHER_LIMIT_MS = 1500;       // LAN host candidates are normally ready well before this
  const SOCKET_RETRY_FIRST_MS = 1000;
  const SOCKET_RETRY_MAX_MS = 10000;
  const TAP_MIN_INTERVAL_MS = 500;        // DMHelper accepts 2 pings per second
  const RIPPLE_MS = 900;
  const CHIP_QUIET_MS = 4000;
  const CHIP_FLASH_MS = 1200;
  const COORDINATE_DECIMALS = 4;
  const HTTP_CREATED = 201;
  const VIEWER_HEADER = 'X-DMH-Viewer';
  const STORAGE_KEY = 'dmhelper.table.viewerId';
  const NEUTRAL_COLOUR = '#777777';
  // Zoom and pan of the picture on this device only (pinch, drag, mouse wheel)
  const ZOOM_MAX = 6;
  const ZOOM_SNAP = 1.05;                 // closer than this to 1 snaps back to the whole picture
  const WHEEL_ZOOM_STEP = 0.0015;         // zoom factor per wheel delta unit
  const TAP_MOVE_LIMIT_PX = 10;           // more movement makes a touch a drag, not a tap
  const TAP_MAX_MS = 600;                 // a longer press is not a tap
  // Joining as a player
  const MAX_NAME_LENGTH = 32;
  const JOIN_MIN_INTERVAL_MS = 2000;      // DMHelper accepts one join per 2 s
  const JOIN_ANSWER_TIMEOUT_MS = 4000;
  const NOTICE_MS = 4000;
  const STORAGE_NAME = 'dmhelper.table.playerName';
  const STORAGE_PC = 'dmhelper.table.pcId';
  const STORAGE_AUTO_JOIN = 'dmhelper.table.autoJoin';   // '1': join by itself with the saved name and PC
  const REASON_TAKEN = 'taken';
  const REASON_UNKNOWN_PC = 'unknownPc';
  const REASON_FORGOTTEN = 'forgotten';
  const REASON_NO_CAMPAIGN = 'noCampaign';

  // ---- Elements and addresses ----
  const stage = document.getElementById('stage');
  const video = document.getElementById('video');
  const ripples = document.getElementById('ripples');
  const bar = document.getElementById('bar');
  const chip = document.getElementById('chip');
  const chipDot = document.getElementById('chip-dot');
  const chipText = document.getElementById('chip-text');
  const messageBox = document.getElementById('message');
  const btnJoin = document.getElementById('btn-join');
  const btnChange = document.getElementById('btn-change');
  const btnLeave = document.getElementById('btn-leave');
  const joinForm = document.getElementById('join-form');
  const joinTitle = document.getElementById('join-title');
  const joinName = document.getElementById('join-name');
  const joinPc = document.getElementById('join-pc');
  const joinError = document.getElementById('join-error');
  const joinCancel = document.getElementById('join-cancel');
  const joinSubmit = document.getElementById('join-submit');

  const basePath = location.pathname.replace(/\/(index\.html)?$/, '') || '/table';
  const whepUrl = basePath + '/whep';
  const socketUrl = (location.protocol === 'https:' ? 'wss://' : 'ws://') + location.host + basePath + '/ws';

  // ---- State ----
  let viewerId = sessionStorage.getItem(STORAGE_KEY) || '';
  let colour = NEUTRAL_COLOUR;
  let canPing = false;
  let removed = false;
  let socket = null;
  let socketRetryMs = SOCKET_RETRY_FIRST_MS;
  let peer = null;
  let sessionUrl = null;
  let videoLive = false;
  let videoStarted = false;
  let videoRetryTimer = null;
  let lastTapMs = 0;
  let chipQuietTimer = null;
  let zoom = { scale: 1, x: 0, y: 0 };    // video transform: translate(x, y) scale(scale), origin top left
  const pointers = new Map();             // active pointers: id -> { x, y }
  let tapCandidate = null;                // { id, x, y, time } while one pointer might still be a tap
  let pinch = null;                       // { distance, midX, midY, scale, x, y } at the start of a pinch
  // Players
  let joinable = false;                   // a campaign is open in DMHelper
  let pcs = [];                           // [{ id, name, party, player, playedBy }]
  let identity = noIdentity();
  let autoJoinPending = false;            // try the saved name and PC at the next PC list
  let joinWaiting = false;                // the form sent a join and waits for the answer
  let joinAnswerTimer = null;
  let lastJoinMs = -Infinity;
  let pcChosenByUser = false;

  function noIdentity() {
    return { state: 'none', name: '', pcId: '', pcName: '' };
  }

  function isJoined() {
    return identity.state === 'joined';
  }

  function isOnline() {
    return !removed && !!socket && socket.readyState === WebSocket.OPEN;
  }

  // localStorage can be unavailable (private browsing): joining then works without remembering
  function readStored(key) {
    try {
      return localStorage.getItem(key) || '';
    } catch (error) {
      return '';
    }
  }

  function writeStored(key, value) {
    try {
      if (value) {
        localStorage.setItem(key, value);
      } else {
        localStorage.removeItem(key);
      }
    } catch (error) {
      // not remembered
    }
  }

  // ---- Status chip ----
  function updateChip() {
    chipDot.style.background = colour;
    const label = isJoined() ? identity.name + ' (' + identity.pcName + ')' : 'Live';
    let text;
    if (removed) {
      text = 'Removed';
    } else if (!videoLive) {
      text = isJoined() ? label + ': connecting…' : 'Connecting…';
    } else if (!socket || socket.readyState !== WebSocket.OPEN) {
      text = label + ' (reconnecting to DMHelper…)';
    } else if (canPing) {
      text = label + ': tap the map to ping';
    } else {
      text = label;
    }
    chipText.textContent = text;
    updateButtons();
    bar.classList.remove('quiet');
    clearTimeout(chipQuietTimer);
    if (videoLive && !removed && joinForm.hidden) {
      chipQuietTimer = setTimeout(() => bar.classList.add('quiet'), CHIP_QUIET_MS);
    }
  }

  function updateButtons() {
    const online = isOnline();
    btnJoin.hidden = !(online && joinable && !isJoined());
    btnChange.hidden = !(online && isJoined());
    btnLeave.hidden = !(online && isJoined());
  }

  function flashChip(text, durationMs) {
    chipText.textContent = text;
    bar.classList.remove('quiet');
    chip.classList.add('flash');
    setTimeout(() => {
      chip.classList.remove('flash');
      updateChip();
    }, durationMs || CHIP_FLASH_MS);
  }

  function showMessage(text) {
    messageBox.textContent = text;
    messageBox.hidden = false;
  }

  // ---- Video (WHEP) ----
  function waitForIceGathering(pc) {
    return new Promise((resolve) => {
      if (pc.iceGatheringState === 'complete') {
        resolve();
        return;
      }
      const timer = setTimeout(resolve, ICE_GATHER_LIMIT_MS);
      pc.addEventListener('icegatheringstatechange', () => {
        if (pc.iceGatheringState === 'complete') {
          clearTimeout(timer);
          resolve();
        }
      });
    });
  }

  function stopVideo(endSession) {
    clearTimeout(videoRetryTimer);
    videoRetryTimer = null;
    if (endSession && sessionUrl) {
      fetch(sessionUrl, { method: 'DELETE', keepalive: true }).catch(() => {});
    }
    sessionUrl = null;
    if (peer) {
      const old = peer;
      peer = null;
      old.close();
    }
    videoLive = false;
  }

  function scheduleVideoRetry(pc) {
    if (removed || pc !== peer || videoRetryTimer) {
      return;
    }
    videoRetryTimer = setTimeout(() => {
      videoRetryTimer = null;
      // A short "disconnected" can recover on its own
      if (pc === peer && pc.connectionState === 'connected') {
        return;
      }
      startVideo();
    }, VIDEO_RETRY_MS);
  }

  async function startVideo() {
    if (removed) {
      return;
    }
    videoStarted = true;
    stopVideo(true);
    updateChip();

    const pc = new RTCPeerConnection({ iceServers: [] });
    peer = pc;
    pc.addTransceiver('video', { direction: 'recvonly' });
    pc.ontrack = (event) => {
      video.srcObject = (event.streams && event.streams[0]) ? event.streams[0] : new MediaStream([event.track]);
      video.play().catch(() => {});
    };
    pc.onconnectionstatechange = () => {
      if (pc !== peer) {
        return;
      }
      const state = pc.connectionState;
      if (state === 'connected') {
        videoLive = true;
        updateChip();
      } else if (state === 'failed' || state === 'disconnected' || state === 'closed') {
        videoLive = false;
        updateChip();
        scheduleVideoRetry(pc);
      }
    };

    try {
      const offer = await pc.createOffer();
      await pc.setLocalDescription(offer);
      await waitForIceGathering(pc);
      if (pc !== peer) {
        return;
      }
      const headers = { 'Content-Type': 'application/sdp' };
      if (viewerId) {
        headers[VIEWER_HEADER] = viewerId;
      }
      const response = await fetch(whepUrl, { method: 'POST', headers: headers, body: pc.localDescription.sdp });
      if (response.status !== HTTP_CREATED) {
        throw new Error('WHEP answered ' + response.status);
      }
      const answer = await response.text();
      if (pc !== peer) {
        return;
      }
      sessionUrl = response.headers.get('Location');
      await pc.setRemoteDescription({ type: 'answer', sdp: answer });
    } catch (error) {
      console.log('[DMHelper] video:', error);
      scheduleVideoRetry(pc);
    }
  }

  // ---- WebSocket ----
  function send(message) {
    if (socket && socket.readyState === WebSocket.OPEN) {
      message.v = PROTOCOL_VERSION;
      socket.send(JSON.stringify(message));
      return true;
    }
    return false;
  }

  function handleMessage(message) {
    if (!message || message.v !== PROTOCOL_VERSION) {
      return;
    }
    switch (message.type) {
      case 'welcome':
        viewerId = message.viewerId || '';
        sessionStorage.setItem(STORAGE_KEY, viewerId);
        colour = message.colour || NEUTRAL_COLOUR;
        canPing = !!(message.capabilities && message.capabilities.ping);
        // DMHelper makes a reconnecting page anonymous; the PC list follows and may rejoin by itself
        joinable = !!message.joinable;
        identity = noIdentity();
        autoJoinPending = true;
        if (!videoStarted) {
          startVideo();
        }
        updateChip();
        break;
      case 'capabilities':
        canPing = !!message.ping;
        updateChip();
        break;
      case 'reconnectVideo':
        startVideo();
        break;
      case 'removed':
        removed = true;
        stopVideo(true);
        video.srcObject = null;
        if (socket) {
          socket.close();
        }
        sessionStorage.removeItem(STORAGE_KEY);
        closeForm();
        updateChip();
        showMessage('The DM removed you from the table. Reload the page to join again.');
        break;
      case 'pcs':
        handlePcs(message);
        break;
      case 'identity':
        handleIdentity(message);
        break;
      default:
        break;     // newer DMHelper messages this page doesn't know
    }
  }

  // ---- Joining as a player ----
  function asText(value) {
    return (typeof value === 'string') ? value : '';
  }

  function handlePcs(message) {
    const list = Array.isArray(message.list) ? message.list : [];
    pcs = list.filter((pc) => pc && asText(pc.id) && asText(pc.name)).map((pc) => ({
      id: pc.id, name: pc.name, party: asText(pc.party), player: asText(pc.player), playedBy: asText(pc.playedBy)
    }));
    const wasJoinable = joinable;
    joinable = !!message.joinable;
    if (joinable && !wasJoinable) {
      autoJoinPending = true;     // a campaign was opened: rejoin with the saved choice
    }
    if (!joinable) {
      closeForm();
    } else if (!joinForm.hidden) {
      renderPcList(joinPc.value);
    }
    tryAutoJoin();
    updateChip();
  }

  function handleIdentity(message) {
    const reason = asText(message.reason);
    const previous = identity;
    const wasJoined = isJoined();
    if (message.state === 'joined') {
      identity = { state: 'joined', name: asText(message.name), pcId: asText(message.pcId), pcName: asText(message.pcName) };
    } else {
      identity = noIdentity();
    }
    if (asText(message.colour)) {
      colour = message.colour;
    }

    if (isJoined() && !reason) {
      writeStored(STORAGE_NAME, identity.name);
      writeStored(STORAGE_PC, identity.pcId);
      writeStored(STORAGE_AUTO_JOIN, '1');
      if (joinWaiting) {
        closeForm();
      }
    }

    if (reason === REASON_TAKEN || reason === REASON_UNKNOWN_PC) {
      if (joinWaiting) {
        endJoinWait();
        showJoinError(reason === REASON_TAKEN ? 'Someone else is playing that character now.' : 'That character is no longer in the campaign.');
        renderPcList('');
      } else if (wasJoined && !isJoined()) {
        flashChip('Your character is no longer in the campaign', NOTICE_MS);
        updateButtons();
        return;
      }
    } else if (reason === REASON_FORGOTTEN) {
      writeStored(STORAGE_NAME, '');
      writeStored(STORAGE_PC, '');
      writeStored(STORAGE_AUTO_JOIN, '');
      autoJoinPending = false;
      closeForm();
      flashChip('The DM removed you as ' + previous.name + ' (' + previous.pcName + ')', NOTICE_MS);
      updateButtons();
      return;
    } else if (reason === REASON_NO_CAMPAIGN) {
      closeForm();
      if (wasJoined) {
        flashChip('The DM closed the campaign', NOTICE_MS);
        updateButtons();
        return;
      }
    }
    updateChip();
  }

  // The saved PC once per welcome (or campaign opened), if it is listed and free
  function tryAutoJoin() {
    if (!autoJoinPending || !joinable || isJoined() || !joinForm.hidden) {
      return;
    }
    autoJoinPending = false;
    if (readStored(STORAGE_AUTO_JOIN) !== '1') {
      return;
    }
    const name = readStored(STORAGE_NAME);
    const pc = pcs.find((entry) => entry.id === readStored(STORAGE_PC));
    if (name && pc && !pc.playedBy) {
      sendJoin(name, pc.id, false);
    }
  }

  function sendJoin(name, pcId, fromForm) {
    const waitMs = Math.max(0, lastJoinMs + JOIN_MIN_INTERVAL_MS - Date.now());
    if (fromForm) {
      joinWaiting = true;
      joinSubmit.disabled = true;
      hideJoinError();
      clearTimeout(joinAnswerTimer);
      joinAnswerTimer = setTimeout(() => {
        if (joinWaiting) {
          endJoinWait();
          showJoinError('DMHelper did not answer. Try again.');
        }
      }, waitMs + JOIN_ANSWER_TIMEOUT_MS);
    }
    const doSend = () => {
      lastJoinMs = Date.now();
      if (!send({ type: 'join', name: name, pcId: pcId }) && fromForm) {
        endJoinWait();
        showJoinError('Not connected to DMHelper right now.');
      }
    };
    if (waitMs > 0) {
      setTimeout(doSend, waitMs);
    } else {
      doSend();
    }
  }

  function endJoinWait() {
    joinWaiting = false;
    clearTimeout(joinAnswerTimer);
    joinAnswerTimer = null;
    joinSubmit.disabled = false;
  }

  // D5: the PC this device played last if it is free, else the free PC whose stored player has this name
  function suggestPc(name) {
    const isFree = (pc) => !pc.playedBy || pc.id === identity.pcId;
    const last = pcs.find((pc) => pc.id === readStored(STORAGE_PC));
    if (last && isFree(last)) {
      return last.id;
    }
    const wanted = name.trim().toLowerCase();
    if (wanted) {
      const match = pcs.find((pc) => isFree(pc) && pc.player.trim().toLowerCase() === wanted);
      if (match) {
        return match.id;
      }
    }
    return '';
  }

  // All PCs grouped by party (in DMHelper's order); taken PCs are shown but can't be picked
  function renderPcList(selectedId) {
    while (joinPc.firstChild) {
      joinPc.removeChild(joinPc.firstChild);
    }
    const placeholder = document.createElement('option');
    placeholder.value = '';
    placeholder.textContent = pcs.length ? 'Choose your character' : 'No characters in this campaign';
    joinPc.appendChild(placeholder);

    const groups = new Map();
    pcs.forEach((pc) => {
      if (!groups.has(pc.party)) {
        groups.set(pc.party, []);
      }
      groups.get(pc.party).push(pc);
    });
    let selectable = false;
    groups.forEach((members, party) => {
      const group = document.createElement('optgroup');
      group.label = party || 'Party';
      members.forEach((pc) => {
        const option = document.createElement('option');
        const taken = !!pc.playedBy && pc.id !== identity.pcId;
        option.value = pc.id;
        option.textContent = taken ? pc.name + ' (' + pc.playedBy + ' is playing)' : pc.name;
        option.disabled = taken;
        if (pc.id === selectedId && !taken) {
          selectable = true;
        }
        group.appendChild(option);
      });
      joinPc.appendChild(group);
    });
    joinPc.value = selectable ? selectedId : '';
  }

  function showJoinError(message) {
    joinError.textContent = message;
    joinError.hidden = false;
  }

  function hideJoinError() {
    joinError.textContent = '';
    joinError.hidden = true;
  }

  function openForm() {
    if (!isOnline() || !joinable) {
      return;
    }
    joinTitle.textContent = isJoined() ? 'Change name or character' : 'Join as a player';
    joinSubmit.textContent = isJoined() ? 'Change' : 'Join';
    joinName.value = isJoined() ? identity.name : readStored(STORAGE_NAME);
    pcChosenByUser = false;
    hideJoinError();
    endJoinWait();
    renderPcList(isJoined() ? identity.pcId : suggestPc(joinName.value));
    joinForm.hidden = false;
    updateChip();
    if (!joinName.value) {
      joinName.focus();
    }
  }

  function closeForm() {
    endJoinWait();
    if (!joinForm.hidden) {
      joinForm.hidden = true;
      joinName.blur();
    }
  }

  function submitJoin() {
    const name = joinName.value.trim();
    if (!name || name.length > MAX_NAME_LENGTH) {
      showJoinError('Enter a name of 1 to ' + MAX_NAME_LENGTH + ' characters.');
      return;
    }
    if (!joinPc.value) {
      showJoinError('Choose your character.');
      return;
    }
    sendJoin(name, joinPc.value, true);
  }

  btnJoin.addEventListener('click', openForm);
  btnChange.addEventListener('click', openForm);
  btnLeave.addEventListener('click', () => {
    // Back to watching: keep the name and PC as the suggestion, but don't rejoin by itself
    writeStored(STORAGE_AUTO_JOIN, '');
    autoJoinPending = false;
    send({ type: 'leave' });
  });
  joinCancel.addEventListener('click', () => {
    closeForm();
    updateChip();
  });
  joinName.addEventListener('input', () => {
    // Follow the typed name until a PC is picked by hand
    if (!pcChosenByUser && !isJoined()) {
      const suggested = suggestPc(joinName.value);
      if (suggested) {
        joinPc.value = suggested;
      }
    }
  });
  joinPc.addEventListener('change', () => {
    pcChosenByUser = true;
    hideJoinError();
  });
  joinForm.addEventListener('submit', (event) => {
    event.preventDefault();
    submitJoin();
  });

  function connectSocket() {
    if (removed) {
      return;
    }
    const ws = new WebSocket(socketUrl);
    socket = ws;
    ws.onopen = () => {
      socketRetryMs = SOCKET_RETRY_FIRST_MS;
      send({ type: 'hello', client: CLIENT_VERSION, viewerToken: viewerId });
      updateChip();
    };
    ws.onmessage = (event) => {
      try {
        handleMessage(JSON.parse(event.data));
      } catch (error) {
        console.log('[DMHelper] bad message:', error);
      }
    };
    ws.onclose = () => {
      if (socket !== ws) {
        return;
      }
      socket = null;
      updateChip();
      if (!removed) {
        setTimeout(connectSocket, socketRetryMs);
        socketRetryMs = Math.min(socketRetryMs * 2, SOCKET_RETRY_MAX_MS);
      }
    };
  }

  // ---- Taps ----
  // The point as 0-1 over the video picture (letterbox bars excluded), or null.
  function framePoint(clientX, clientY) {
    const width = video.videoWidth;
    const height = video.videoHeight;
    if (!width || !height) {
      return null;
    }
    const box = video.getBoundingClientRect();
    const scale = Math.min(box.width / width, box.height / height);
    const shownWidth = width * scale;
    const shownHeight = height * scale;
    const left = box.left + (box.width - shownWidth) / 2;
    const top = box.top + (box.height - shownHeight) / 2;
    const x = (clientX - left) / shownWidth;
    const y = (clientY - top) / shownHeight;
    if (x < 0 || x > 1 || y < 0 || y > 1) {
      return null;
    }
    return { x: Number(x.toFixed(COORDINATE_DECIMALS)), y: Number(y.toFixed(COORDINATE_DECIMALS)) };
  }

  function ripple(clientX, clientY) {
    const ring = document.createElement('div');
    ring.className = 'ripple';
    ring.style.left = clientX + 'px';
    ring.style.top = clientY + 'px';
    ring.style.color = colour;
    ripples.appendChild(ring);
    setTimeout(() => ring.remove(), RIPPLE_MS);
  }

  function handleTap(clientX, clientY) {
    // framePoint reads the video's on-screen box, so it already allows for zoom and pan
    const point = framePoint(clientX, clientY);
    if (!point) {
      return;
    }
    if (!canPing) {
      flashChip('Pinging is not available right now');
      return;
    }
    const now = Date.now();
    if (now - lastTapMs < TAP_MIN_INTERVAL_MS) {
      return;
    }
    if (send({ type: 'ping', x: point.x, y: point.y })) {
      lastTapMs = now;
      ripple(clientX, clientY);
    }
  }

  // ---- Zoom and pan (this device only; DMHelper and the other viewers are not affected) ----
  function applyZoom() {
    // Keep the zoomed picture covering the window: no empty space can be dragged into view
    const width = stage.clientWidth;
    const height = stage.clientHeight;
    zoom.scale = Math.min(Math.max(zoom.scale, 1), ZOOM_MAX);
    if (zoom.scale < ZOOM_SNAP && !pinch) {
      zoom = { scale: 1, x: 0, y: 0 };
    }
    zoom.x = Math.min(0, Math.max(width - width * zoom.scale, zoom.x));
    zoom.y = Math.min(0, Math.max(height - height * zoom.scale, zoom.y));
    video.style.transform = (zoom.scale === 1) ? '' : `translate(${zoom.x}px, ${zoom.y}px) scale(${zoom.scale})`;
  }

  // Zoom to newScale keeping the picture point under (clientX, clientY) where it is
  function zoomAround(clientX, clientY, newScale, from) {
    const contentX = (clientX - from.x) / from.scale;
    const contentY = (clientY - from.y) / from.scale;
    zoom.scale = Math.min(Math.max(newScale, 1), ZOOM_MAX);
    zoom.x = clientX - contentX * zoom.scale;
    zoom.y = clientY - contentY * zoom.scale;
    applyZoom();
  }

  function startPinch() {
    const [a, b] = Array.from(pointers.values());
    pinch = {
      distance: Math.max(1, Math.hypot(b.x - a.x, b.y - a.y)),
      midX: (a.x + b.x) / 2,
      midY: (a.y + b.y) / 2,
      scale: zoom.scale,
      x: zoom.x,
      y: zoom.y
    };
  }

  function movePinch() {
    const [a, b] = Array.from(pointers.values());
    const distance = Math.max(1, Math.hypot(b.x - a.x, b.y - a.y));
    const midX = (a.x + b.x) / 2;
    const midY = (a.y + b.y) / 2;
    // Scale around the starting midpoint, then follow the midpoint as the fingers move
    const contentX = (pinch.midX - pinch.x) / pinch.scale;
    const contentY = (pinch.midY - pinch.y) / pinch.scale;
    zoom.scale = Math.min(Math.max(pinch.scale * distance / pinch.distance, 1), ZOOM_MAX);
    zoom.x = midX - contentX * zoom.scale;
    zoom.y = midY - contentY * zoom.scale;
    applyZoom();
  }

  stage.addEventListener('pointerdown', (event) => {
    if (removed) {
      return;
    }
    event.preventDefault();
    if (video.paused && video.srcObject) {
      video.play().catch(() => {});   // some mobile browsers need a tap to start playback
    }
    pointers.set(event.pointerId, { x: event.clientX, y: event.clientY });
    if (pointers.size === 1) {
      tapCandidate = { id: event.pointerId, x: event.clientX, y: event.clientY, time: Date.now() };
    } else {
      // A second finger: a pinch, never a tap
      tapCandidate = null;
      if (pointers.size === 2) {
        startPinch();
      }
    }
  });

  stage.addEventListener('pointermove', (event) => {
    const last = pointers.get(event.pointerId);
    if (!last) {
      return;
    }
    const dx = event.clientX - last.x;
    const dy = event.clientY - last.y;
    pointers.set(event.pointerId, { x: event.clientX, y: event.clientY });

    if (tapCandidate && tapCandidate.id === event.pointerId &&
        Math.hypot(event.clientX - tapCandidate.x, event.clientY - tapCandidate.y) > TAP_MOVE_LIMIT_PX) {
      tapCandidate = null;   // a drag
    }

    if (pinch && pointers.size >= 2) {
      movePinch();
    } else if (pointers.size === 1 && !tapCandidate && zoom.scale > 1) {
      zoom.x += dx;
      zoom.y += dy;
      applyZoom();
    }
  });

  function endPointer(event, cancelled) {
    if (!pointers.delete(event.pointerId)) {
      return;
    }
    if (pointers.size < 2 && pinch) {
      pinch = null;
      applyZoom();   // snaps back to the whole picture if it was pinched nearly closed
    }
    const candidate = tapCandidate;
    tapCandidate = null;
    if (!cancelled && candidate && candidate.id === event.pointerId && pointers.size === 0 &&
        Date.now() - candidate.time <= TAP_MAX_MS) {
      handleTap(event.clientX, event.clientY);
    }
  }
  stage.addEventListener('pointerup', (event) => endPointer(event, false));
  stage.addEventListener('pointercancel', (event) => endPointer(event, true));

  // Mouse wheel or trackpad on a computer
  stage.addEventListener('wheel', (event) => {
    event.preventDefault();
    zoomAround(event.clientX, event.clientY, zoom.scale * Math.exp(-event.deltaY * WHEEL_ZOOM_STEP), { ...zoom });
  }, { passive: false });

  // iOS Safari ignores user-scalable=no: stop its own page zoom so pinches reach the handlers above
  ['gesturestart', 'gesturechange', 'gestureend'].forEach((name) => {
    document.addEventListener(name, (event) => event.preventDefault(), { passive: false });
  });
  window.addEventListener('resize', applyZoom);

  stage.addEventListener('contextmenu', (event) => event.preventDefault());

  // Free the video session at once when the page goes away
  window.addEventListener('pagehide', () => stopVideo(true));

  // ---- Start ----
  updateChip();
  connectSocket();
  setTimeout(() => {
    if (!videoStarted) {
      startVideo();
    }
  }, VIDEO_START_FALLBACK_MS);
})();
