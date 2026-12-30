# Time, counters and overlays {#ch-time}

<!--
Writer brief (WP3, order 11). Written 2026-12-05 from C18, R121-R132, M60-M64 and code: overlayseditdialog.cpp (types
and defaults), popupspreviewframe.cpp (overlay/audio panel), timeanddateframe.ui, countdownframe.ui.
No travel integration exists: moving the party token doesn't advance time (M15).
Markers: VERIFY = read from code, not yet seen in the app.
-->

Keeping track of time matters: how many days until the ritual, how long the torches last, how many rounds until the
ceiling collapses. DMHelper has a campaign calendar and clock, a countdown timer, and *overlays*: counters and timers
shown on top of the Player's Window.

## The calendar and clock {#time-calendar}

Open the calendar with <kbd>Ctrl</kbd>+<kbd>K</kbd>.

- **Choose a calendar**: DMHelper comes with the everyday Gregorian calendar and the Harptos calendar of the Forgotten
  Realms, with its festival days. Your choice is saved with the campaign.
- **Set the date**: type the day and year and choose the month. Special days (festivals, holidays) are named when
  you land on one.
- **Set the time**: type it, or drag the clock's hand.
- **Next Day** moves to the next day and sets the time to 07:00, ready for the party to set off in the morning.

The date and time are saved with the campaign, so every session starts when the last one ended.

Time doesn't move on by itself. Moving the party token on a world map, finishing a battle or a long rest don't change
the clock; you move time on when the story says so.
<!-- VERIFY: month selector control and the clock-hand drag (timeanddateframe.cpp:92-114). -->

::: note
The calendars are defined in the calendar file set in **Options** (**Calendar File**). To add your own calendar, copy
the shipped file and add one; the *Ruleset & Templates* guide describes the format. DMHelper never overwrites your
calendar file when it updates.
:::

## The countdown {#time-countdown}

::: note
The countdown timer isn't on the ribbon in this version. For a timer your players can see, use a **Timer** overlay
(see [Overlays](#time-overlays)).
:::

The countdown timer is for a real-time puzzle, a bomb, or "you have five minutes to
decide".

1. Set the **Hours**, **Minutes** and **Seconds**.
2. Click **Start**. Click it again to pause.
3. **Reset** puts it back to the time you set.
4. **Publish** shows the countdown to your players in a small separate window you can move onto their screen.

The countdown isn't saved: it starts afresh each time you start DMHelper.
<!-- VERIFY: Start/Stop toggle label, and that Publish opens a separate movable window rather than drawing on the
     Player's Window (R128). -->

## Overlays {#time-overlays}

Overlays are small displays that sit on top of whatever is on the Player's Window: a counter, a timer, or
Daggerheart's Fear. They stay visible whatever you publish (maps, battles, text) until you hide them.

### Add and arrange overlays {#time-overlays-edit}

Click **Overlays** in the toolbox's **Player's Window** group to open the **Overlays** dialog:

- **Add Layer...** adds an overlay. Choose **Counter**, **Timer** or **Fear**.
- **Remove Layer...** removes the selected overlay. There's no undo.
- The up and down buttons change the order. Overlays are stacked on the Player's Window in this order.
- Each overlay's row has a tick box to show or hide it, and its own controls (below).

<!-- VERIFY: where overlays sit on the Player's Window (corner/edge), and whether Remove asks to confirm (M60 says no). -->

### Counter {#time-counter}

A number with plus and minus buttons, starting at 10. Use it for anything you count down or up in front of the
players: torches left, ritual progress, a clock of doom.

### Timer {#time-timer}

A countdown in minutes and seconds, starting at 10 minutes. Set the time in seconds, then use the play/stop button.
The timer stops at zero. It keeps running even when you stop publishing.

### Fear (Daggerheart) {#time-fear}

Daggerheart campaigns start with a **Fear** overlay. It shows the GM's Fear on the Player's Window as a row of icons,
up to 12. Click an icon to set Fear to that number; click the highest lit icon to take one away. Fear is saved with
the campaign.

The overlay controls also appear in a panel at the side of the main window, so you can change a counter or Fear
without opening the **Overlays** dialog.
<!-- VERIFY: the side panel (PopupsPreviewFrame) shows overlay controls as well as playing audio, and how Fear is
     changed there (FearFrame, R129). -->

## What's saved {#time-persistence}

| With the campaign | Not saved |
|---|---|
| The calendar, date and time; overlays, their order, visibility, counter values, timer times and Fear | Whether a timer is running; the countdown |

## Related {#time-related}

- [Player screen and privacy](#ch-player-screen)
- [Maps and world travel](#ch-maps): measuring journeys with the **Path** tool.
