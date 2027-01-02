cmake_minimum_required(VERSION 3.16)

if (CMAKE_HOST_APPLE)
    set(DMH_MACOS_ARCH "" CACHE STRING "macOS VLC architecture (x64 or arm64)")
    if (DMH_MACOS_ARCH STREQUAL "x64")
        set(CMAKE_OSX_ARCHITECTURES "x86_64")
    elseif (DMH_MACOS_ARCH STREQUAL "arm64")
        set(CMAKE_OSX_ARCHITECTURES "arm64")
    endif()
endif()

project(DMHelper LANGUAGES CXX)

# -------------------------------------------------
# C++ standard
# -------------------------------------------------
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# -------------------------------------------------
# Qt 6
# -------------------------------------------------
if (WIN32)
    # Resolve Qt6_DIR robustly when IDE profiles or presets provide a stale path.
    set(_dmh_qt6_candidates)

    if (DMH_WINDOWS_ARCH STREQUAL "arm64")
        list(APPEND _dmh_qt6_candidates
            "C:/Qt/6.10.3/msvc2022_arm64/lib/cmake/Qt6"
            "C:/Qt/6.10.3/msvc2022_64/lib/cmake/Qt6")
    else()
        list(APPEND _dmh_qt6_candidates
            "C:/Qt/6.10.3/msvc2022_64/lib/cmake/Qt6"
            "C:/Qt/6.10.3/msvc2022_arm64/lib/cmake/Qt6")
    endif()

    if (DEFINED ENV{Qt6_DIR})
        list(PREPEND _dmh_qt6_candidates "$ENV{Qt6_DIR}")
        list(PREPEND _dmh_qt6_candidates "$ENV{Qt6_DIR}/lib/cmake/Qt6")
    endif()

    if (DEFINED Qt6_DIR)
        if (EXISTS "${Qt6_DIR}/Qt6Config.cmake")
            list(PREPEND _dmh_qt6_candidates "${Qt6_DIR}")
        else()
            message(WARNING "Qt6_DIR is set but invalid: ${Qt6_DIR}. Searching fallback Qt paths.")
        endif()
    endif()

    foreach (_dmh_qt6_candidate IN LISTS _dmh_qt6_candidates)
        if (EXISTS "${_dmh_qt6_candidate}/Qt6Config.cmake")
            set(Qt6_DIR "${_dmh_qt6_candidate}" CACHE PATH "Path to Qt6Config.cmake folder" FORCE)

            get_filename_component(_dmh_qt6_cmake_dir "${_dmh_qt6_candidate}" DIRECTORY)
            get_filename_component(_dmh_qt6_lib_dir "${_dmh_qt6_cmake_dir}" DIRECTORY)
            get_filename_component(_dmh_qt6_root "${_dmh_qt6_lib_dir}" DIRECTORY)
            list(PREPEND CMAKE_PREFIX_PATH "${_dmh_qt6_root}")

            message(STATUS "Using Qt6_DIR=${Qt6_DIR}")
            break()
        endif()
    endforeach()
endif()

find_package(Qt6 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    Xml
    Multimedia
    MultimediaWidgets
    OpenGL
    OpenGLWidgets
    Network
    UiTools
    WebSockets
)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# -------------------------------------------------
# Sources (explicit, no globbing!)
# -------------------------------------------------
set(DMHELPER_SOURCES
    # --- Shared library sources ---
    ../../DMHelperShared/src/dmhlogon.cpp
    ../../DMHelperShared/src/dmhlogon_private.cpp
    ../../DMHelperShared/src/dmhnetworkdata.cpp
    ../../DMHelperShared/src/dmhnetworkdata_private.cpp
    ../../DMHelperShared/src/dmhnetworkdatafactory.cpp
    ../../DMHelperShared/src/dmhnetworkmanager.cpp
    ../../DMHelperShared/src/dmhnetworkmanager_private.cpp
    ../../DMHelperShared/src/dmhnetworkobserver.cpp
    ../../DMHelperShared/src/dmhnetworkobserver_private.cpp
    ../../DMHelperShared/src/dmhobjectbase.cpp
    ../../DMHelperShared/src/dmhobjectbase_private.cpp
    ../../DMHelperShared/src/dmhpayload.cpp
    ../../DMHelperShared/src/dmhpayload_private.cpp
    ../../DMHelperShared/src/dmhshared.cpp

    # --- Application sources ---
    aboutdialog.cpp
    attack.cpp
    audiofactory.cpp
    audioplaybackframe.cpp
    audiotrack.cpp
    audiotrackedit.cpp
    audiotrackfile.cpp
    audiotracksyrinscape.cpp
    audiotracksyrinscapeonline.cpp
    audiotrackurl.cpp
    audiotrackyoutube.cpp
    basicdate.cpp
    basicdateserver.cpp
    battlecombatantwidget.cpp
    battledialogeffectsettings.cpp
    battledialogeffectsettingsbase.cpp
    battledialogeffectsettingsfire.cpp
    battledialogeffectsettingslight.cpp
    battledialogeffectsettingsobjectvideo.cpp
    battledialogeffectsettingssmoke.cpp
    battledialogeffectsettingssparks.cpp
    battledialogevent.cpp
    battledialogeventdamage.cpp
    battledialogeventnewround.cpp
    battledialogeventresetresources.cpp
    battledialoggraphicsscene.cpp
    battledialoggraphicsscenemousehandler.cpp
    battledialoggraphicsview.cpp
    battledialoglogger.cpp
    battledialoglogview.cpp
    battledialogmodel.cpp
    battledialogmodelcharacter.cpp
    battledialogmodelcombatant.cpp
    battledialogmodelcombatantgroup.cpp
    battledialogmodelinitiativeevent.cpp
    battledialogmodeleffect.cpp
    battledialogmodeleffectcone.cpp
    battledialogmodeleffectcube.cpp
    battledialogmodeleffectfactory.cpp
    battledialogmodeleffectline.cpp
    battledialogmodeleffectobject.cpp
    battledialogmodeleffectobjectvideo.cpp
    battledialogmodeleffectfire.cpp
    battledialogmodeleffectlight.cpp
    battledialogmodeleffectsmoke.cpp
    battledialogmodeleffectsparks.cpp
    battledialogmodeleffectradius.cpp
    battledialogmodeleffectshape.cpp
    battledialogmodelmonsterbase.cpp
    battledialogmodelmonsterclass.cpp
    battledialogmodelmonstercombatant.cpp
    battledialogmodelobject.cpp
    battleframe.cpp
    battleframemapdrawer.cpp
    battleframestate.cpp
    battleframestatemachine.cpp
    battletokenhealthbar.cpp
    bestiary.cpp
    bestiaryexportdialog.cpp
    bestiaryfindtokendialog.cpp
    bestiarypopulatetokensdialog.cpp
    bestiarytemplatedialog.cpp
    camerarect.cpp
    camerascene.cpp
    campaign.cpp
    campaignexporter.cpp
    campaignnotesdialog.cpp
    campaignobjectbase.cpp
    campaignobjectfactory.cpp
    campaignobjectframe.cpp
    controlhub.cpp
    framehost.cpp
    playmodecontroller.cpp
    stagingpanelframe.cpp
    campaignobjectframestack.cpp
    campaigntree.cpp
    campaigntreeactivestack.cpp
    campaigntreeitem.cpp
    campaigntreemodel.cpp
    character.cpp
    characterimportdialog.cpp
    characterimporter.cpp
    characterimportheroforge.cpp
    characterimportheroforgedata.cpp
    characterimportheroforgedialog.cpp
    charactertemplateframe.cpp
    characterv2.cpp
    characterv2converter.cpp
    clockframe.cpp
    colorpushbutton.cpp
    combatant.cpp
    combatantdialog.cpp
    combatantfactory.cpp
    combatantreference.cpp
    combatantrolloverframe.cpp
    combatantselectdialog.cpp
    combatantgroupwidget.cpp
    combatanttemplateadapter.cpp
    combatanttemplateframe.cpp
    combatantwidget.cpp
    combatantwidgetbase.cpp
    complicationdata.cpp
    conditions.cpp
    conditionseditdialog.cpp
    configurelockedgriddialog.cpp
    countdownframe.cpp
    countdownsubframe.cpp
    customtable.cpp
    customtableentry.cpp
    customtableframe.cpp
    dice.cpp
    dicerolldialog.cpp
    dicerolldialogcombatants.cpp
    dicerollframe.cpp
    discordposter.cpp
    dmh_opengl.cpp
    dmh_vlc.cpp
    dmhcache.cpp
    dmhcrashhandler.cpp
    dmhelperribbon.cpp
    dmhfilereader.cpp
    dmhlogger.cpp
    dmhmessagebox.cpp
    dmhwaitingdialog.cpp
    dmscreentabwidget.cpp
    emptycampaignframe.cpp
    encounterbattle.cpp
    encounterfactory.cpp
    encountertext.cpp
    encountertextedit.cpp
    encountertextlinked.cpp
    entryswitchprofiler.cpp
    equipmentserver.cpp
    expertisedialog.cpp
    exportdialog.cpp
    exportworker.cpp
    fearframe.cpp
    fowgraphicsitem.cpp
    globalsearch.cpp
    globalsearchframe.cpp
    grid.cpp
    gridconfig.cpp
    gridsizer.cpp
    helpdialog.cpp
    initiativelistcombatantwidget.cpp
    initiativelistdialog.cpp
    initiativeeventwidget.cpp
    itemselectdialog.cpp
    layer.cpp
    layerblank.cpp
    layerdraw.cpp
    layerdrawengine.cpp
    layerdrawobject.cpp
    layerdrawshape.cpp
    layerdrawstate.cpp
    layereffect.cpp
    layereffectsettings.cpp
    layerfow.cpp
    layerfowsettings.cpp
    layerframe.cpp
    layergrid.cpp
    layerimage.cpp
    layermenubutton.cpp
    layerparticle.cpp
    layerparticlesettings.cpp
    layerreference.cpp
    layerscene.cpp
    layerseditdialog.cpp
    layertokens.cpp
    layertokensdarkeneffect.cpp
    layervideo.cpp
    layervideoeffect.cpp
    layervideoeffectsettings.cpp
    legaldialog.cpp
    legacymapconverter.cpp
    localmediamtxpublisher.cpp
    main.cpp
    mainwindow.cpp
    modeswitch.cpp
    map.cpp
    mapblankdialog.cpp
    mapcolorizedialog.cpp
    mapcolorizefilter.cpp
    mapcontent.cpp
    mapfactory.cpp
    mapmanagerdialog.cpp
    mapmarkerdialog.cpp
    mapmarkergraphicsitem.cpp
    mappartyiconitem.cpp
    mapselectdialog.cpp
    mediamtxapiclient.cpp
    mediamtxconfig.cpp
    mediamtxprocess.cpp
    movementmodehelper.cpp
    monster.cpp
    monsteraction.cpp
    monsteractioneditdialog.cpp
    monsteractionframe.cpp
    monsterclass.cpp
    monsterclassv2.cpp
    monsterclassv2converter.cpp
    monsterfactory.cpp
    mruaction.cpp
    mruhandler.cpp
    networkcontroller.cpp
    networksharecontroller.cpp
    networkshareframe.cpp
    newcampaigndialog.cpp
    newentrydialog.cpp
    objectfactory.cpp
    objectimportdialog.cpp
    objectimportworker.cpp
    optionsaccessor.cpp
    optionscontainer.cpp
    optionsdialog.cpp
    overlay.cpp
    overlaycounter.cpp
    overlayfear.cpp
    overlayframe.cpp
    overlayrenderer.cpp
    overlayseditdialog.cpp
    overlaytimer.cpp
    party.cpp
    partycharactergridframe.cpp
    partyframe.cpp
    partyframecharacter.cpp
    perroundresource.cpp
    pinggraphicsitem.cpp
    placeholder.cpp
    playerwindowframesource.cpp
    popup.cpp
    popupaudio.cpp
    popupspreviewframe.cpp
    presentupdatedialog.cpp
    publishbuttonframe.cpp
    publishbuttonproxy.cpp
    publishbuttonribbon.cpp
    publishframe.cpp
    publishglbattlebackground.cpp
    publishglbattleeffect.cpp
    publishglbattleeffectvideo.cpp
    publishglbattleeffectanimated.cpp
    publishglbattleeffectsmoke.cpp
    publishglbattleeffectfire.cpp
    publishglbattleeffectsparks.cpp
    publishglbattleeffectlight.cpp
    publishglbattlegrid.cpp
    publishglbattleimagerenderer.cpp
    publishglbattleobject.cpp
    publishglbattlerenderer.cpp
    publishglbattletoken.cpp
    publishglbattlevideorenderer.cpp
    publishglframe.cpp
    publishglimage.cpp
    publishglimagerenderer.cpp
    publishglobject.cpp
    publishglrect.cpp
    publishglrenderer.cpp
    publishglscene.cpp
    publishgltextrenderer.cpp
    publishgltokenhighlight.cpp
    publishgltokenhighlighteffect.cpp
    publishgltokenhighlighthealthbar.cpp
    publishgltokenhighlightref.cpp
    publishgltransition.cpp
    publishswapoverlay.cpp
    publishtransitionsdialog.cpp
    publishwindow.cpp
    quickref.cpp
    quickrefdatawidget.cpp
    quickrefframe.cpp
    randommarketdialog.cpp
    remoteinputrouter.cpp
    ribbonframe.cpp
    ribbonframetext.cpp
    ribbonmain.cpp
    ribbontabaudio.cpp
    ribbontablegacy.cpp
    ribbontabbattle.cpp
    ribbontabbattlemap.cpp
    ribbontabbattleview.cpp
    ribbontabcampaign.cpp
    ribbontabfile.cpp
    ribbontabtext.cpp
    ribbontabtools.cpp
    ribbontabmap.cpp
    toolboxgroupframe.cpp
    controlgroupmanager.cpp
    flowlayout.cpp
    ribbontabworldmap.cpp
    rulefactory.cpp
    rulehealth.cpp
    rulehealth5e.cpp
    rulehealthdaggerheart.cpp
    ruleinitiative.cpp
    ruleinitiative2e.cpp
    ruleinitiative5e.cpp
    ruleinitiativegroup.cpp
    ruleinitiativegroupmonsters.cpp
    ruleinitiativenone.cpp
    ruleset.cpp
    scaledpixmap.cpp
    selectcombatantdialog.cpp
    selectitemdialog.cpp
    selectstringdialog.cpp
    selectzoom.cpp
    shareqrcode.cpp
    shareqrdialog.cpp
    sidepanelframe.cpp
    smoketestrunner.cpp
    smoketestrunnerstream.cpp
    smoketestrunnertable.cpp
    soundboardframe.cpp
    soundboardgroup.cpp
    soundboardgroupframe.cpp
    soundboardtrack.cpp
    soundboardtrackframe.cpp
    spell.cpp
    spellbook.cpp
    spellbooktemplatedialog.cpp
    spellbookfactory.cpp
    spellslotlevelbutton.cpp
    spellslotradiobutton.cpp
    spellv2.cpp
    spellv2converter.cpp
    streamcapturegl.cpp
    streamencodervlc.cpp
    streamframepacer.cpp
    streamnetworkaddress.cpp
    tablecampaignlink.cpp
    tableplayerlist.cpp
    tableprotocol.cpp
    tableserver.cpp
    templatefactory.cpp
    templateframe.cpp
    templateobject.cpp
    templateobjectnotifier.cpp
    templatefieldformat.cpp
    intfieldkeyhandler.cpp
    templateresourcelayout.cpp
    textbrowsermargins.cpp
    texteditformatterframe.cpp
    texteditmargins.cpp
    textpublishdialog.cpp
    texttranslatedialog.cpp
    timeanddateframe.cpp
    tokeneditdialog.cpp
    tokeneditor.cpp
    undofowbase.cpp
    undofowfill.cpp
    undofowpath.cpp
    undofowpoint.cpp
    undofowpolygon.cpp
    undofowshape.cpp
    undobattle.cpp
    undolayer.cpp
    undocampaignobject.cpp
    undomarker.cpp
    undosupport.cpp
    undotextdocument.cpp
    unselectedellipse.cpp
    unselectedpixmap.cpp
    unselectedpolygon.cpp
    unselectedrect.cpp
    updatechecker.cpp
    videoplayer.cpp
    videoplayergl.cpp
    videoplayerglplayer.cpp
    videoplayerglscreenshot.cpp
    videoplayerglvideo.cpp
    videoplayerscreenshot.cpp
    welcomeframe.cpp
    whatsnewdialog.cpp
    whepproxy.cpp
    workspaceframe.cpp
    dmhstyle.cpp
    themediconengine.cpp
    # Third party (vendored, unmodified)
    thirdparty/qrcodegen/qrcodegen.cpp
)

set(DMHELPER_HEADERS
    # --- Shared library sources ---
    ../../DMHelperShared/inc/dmhglobal.h
    ../../DMHelperShared/inc/dmhlogon.h
    ../../DMHelperShared/inc/dmhnetworkdata.h
    ../../DMHelperShared/inc/dmhnetworkmanager.h
    ../../DMHelperShared/inc/dmhnetworkobserver.h
    ../../DMHelperShared/inc/dmhobjectbase.h
    ../../DMHelperShared/inc/dmhpayload.h
    ../../DMHelperShared/src/dmhlogon_private.h
    ../../DMHelperShared/src/dmhnetworkdata_private.h
    ../../DMHelperShared/src/dmhnetworkdatafactory.h
    ../../DMHelperShared/src/dmhnetworkmanager_private.h
    ../../DMHelperShared/src/dmhnetworkobserver_private.h
    ../../DMHelperShared/src/dmhobjectbase_private.h
    ../../DMHelperShared/src/dmhpayload_private.h
    ../../DMHelperShared/src/dmhshared.h

    # --- Application sources ---
    aboutdialog.h
    attack.h
    audiofactory.h
    audioplaybackframe.h
    audiotrack.h
    audiotrackedit.h
    audiotrackfile.h
    audiotracksyrinscape.h
    audiotracksyrinscapeonline.h
    audiotrackurl.h
    audiotrackyoutube.h
    basicdate.h
    basicdateserver.h
    battlecombatantwidget.h
    battledialogeffectsettings.h
    battledialogeffectsettingsbase.h
    battledialogeffectsettingsfire.h
    battledialogeffectsettingslight.h
    battledialogeffectsettingsobjectvideo.h
    battledialogeffectsettingssmoke.h
    battledialogeffectsettingssparks.h
    battledialogevent.h
    battledialogeventdamage.h
    battledialogeventnewround.h
    battledialogeventresetresources.h
    battledialoggraphicsscene.h
    battledialoggraphicsscenemousehandler.h
    battledialoggraphicsview.h
    battledialoglogger.h
    battledialoglogview.h
    battledialogmodel.h
    battledialogmodelcharacter.h
    battledialogmodelcombatant.h
    battledialogmodelcombatantgroup.h
    battledialogmodelinitiativeevent.h
    battledialogmodeleffect.h
    battledialogmodeleffectcone.h
    battledialogmodeleffectcube.h
    battledialogmodeleffectfactory.h
    battledialogmodeleffectline.h
    battledialogmodeleffectobject.h
    battledialogmodeleffectobjectvideo.h
    battledialogmodeleffectfire.h
    battledialogmodeleffectlight.h
    battledialogmodeleffectsmoke.h
    battledialogmodeleffectsparks.h
    battledialogmodeleffectradius.h
    battledialogmodeleffectshape.h
    battledialogmodelmonsterbase.h
    battledialogmodelmonsterclass.h
    battledialogmodelmonstercombatant.h
    battledialogmodelobject.h
    battleframe.h
    battleframemapdrawer.h
    battleframestate.h
    battleframestatemachine.h
    battletokenhealthbar.h
    bestiary.h
    bestiaryexportdialog.h
    bestiaryfindtokendialog.h
    bestiarypopulatetokensdialog.h
    bestiarytemplatedialog.h
    camerarect.h
    camerascene.h
    campaign.h
    campaignexporter.h
    campaignnotesdialog.h
    campaignobjectbase.h
    campaignobjectfactory.h
    campaignobjectframe.h
    controlhub.h
    framehost.h
    playmodecontroller.h
    stagingpanelframe.h
    campaignobjectframestack.h
    campaigntree.h
    campaigntreeactivestack.h
    campaigntreeitem.h
    campaigntreemodel.h
    character.h
    characterimportdialog.h
    characterimporter.h
    characterimportheroforge.h
    characterimportheroforgedata.h
    characterimportheroforgedialog.h
    charactertemplateframe.h
    characterv2.h
    characterv2converter.h
    clockframe.h
    colorpushbutton.h
    combatant.h
    combatantdialog.h
    combatantfactory.h
    combatantreference.h
    combatantrolloverframe.h
    combatantselectdialog.h
    combatantgroupwidget.h
    combatanttemplateadapter.h
    combatanttemplateframe.h
    combatantwidget.h
    combatantwidgetbase.h
    complicationdata.h
    conditions.h
    conditionseditdialog.h
    configurelockedgriddialog.h
    countdownframe.h
    countdownsubframe.h
    customtable.h
    customtableentry.h
    customtableframe.h
    dice.h
    dicerolldialog.h
    dicerolldialogcombatants.h
    dicerollframe.h
    discordposter.h
    dmconstants.h
    dmh_opengl.h
    dmh_vlc.h
    dmhcache.h
    dmhcrashhandler.h
    dmhelperribbon.h
    dmhfilereader.h
    dmhlogger.h
    dmhmessagebox.h
    dmhwaitingdialog.h
    dmscreentabwidget.h
    dmversion.h
    emptycampaignframe.h
    encounterbattle.h
    encounterfactory.h
    encountertext.h
    encountertextedit.h
    encountertextlinked.h
    entryswitchprofiler.h
    equipmentserver.h
    expertisedialog.h
    exportdialog.h
    exportworker.h
    fearframe.h
    fowgraphicsitem.h
    globalsearch.h
    globalsearchframe.h
    glslsimplexnoise.h
    grid.h
    gridconfig.h
    gridsizer.h
    helpdialog.h
    initiativelistcombatantwidget.h
    initiativelistdialog.h
    initiativeeventwidget.h
    istreamencoder.h
    istreamframesource.h
    istreampublisher.h
    itemselectdialog.h
    layer.h
    layerblank.h
    layerdraw.h
    layerdrawengine.h
    layerdrawobject.h
    layerdrawshape.h
    layerdrawstate.h
    layerseditdialog.h
    layereffect.h
    layereffectsettings.h
    layerfow.h
    layerfowsettings.h
    layerframe.h
    layergrid.h
    layerimage.h
    layermenubutton.h
    layerparticle.h
    layerparticlesettings.h
    layerreference.h
    layerscene.h
    layertokens.h
    layertokensdarkeneffect.h
    layervideo.h
    layervideoeffect.h
    layervideoeffectsettings.h
    legaldialog.h
    legacymapconverter.h
    localmediamtxpublisher.h
    mainwindow.h
    modeswitch.h
    map.h
    mapblankdialog.h
    mapcolorizedialog.h
    mapcolorizefilter.h
    mapcontent.h
    mapfactory.h
    mapmanagerdialog.h
    mapmarker.h
    mapmarkerdialog.h
    mapmarkergraphicsitem.h
    mappartyiconitem.h
    mapselectdialog.h
    mediamtxapiclient.h
    mediamtxconfig.h
    mediamtxprocess.h
    movementmodehelper.h
    monster.h
    monsteraction.h
    monsteractioneditdialog.h
    monsteractionframe.h
    monsterclass.h
    monsterclassv2.h
    monsterclassv2converter.h
    monsterfactory.h
    mruaction.h
    mruhandler.h
    networkcontroller.h
    networksharecontroller.h
    networkshareframe.h
    newcampaigndialog.h
    newentrydialog.h
    objectfactory.h
    objectimportdialog.h
    objectimportworker.h
    optionsaccessor.h
    optionscontainer.h
    optionsdialog.h
    overlay.h
    overlaycounter.h
    overlayfear.h
    overlayframe.h
    overlayrenderer.h
    overlayseditdialog.h
    overlaytimer.h
    party.h
    partycharactergridframe.h
    partyframe.h
    partyframecharacter.h
    perroundresource.h
    pinggraphicsitem.h
    placeholder.h
    playerwindowframesource.h
    popup.h
    popupaudio.h
    popupspreviewframe.h
    presentupdatedialog.h
    publishbuttonframe.h
    publishbuttonproxy.h
    publishbuttonribbon.h
    publishframe.h
    publishglbattlebackground.h
    publishglbattleeffect.h
    publishglbattleeffectvideo.h
    publishglbattleeffectanimated.h
    publishglbattleeffectsmoke.h
    publishglbattleeffectfire.h
    publishglbattleeffectsparks.h
    publishglbattleeffectlight.h
    publishglbattlegrid.h
    publishglbattleimagerenderer.h
    publishglbattleobject.h
    publishglbattlerenderer.h
    publishglbattletoken.h
    publishglbattlevideorenderer.h
    publishglframe.h
    publishglimage.h
    publishglimagerenderer.h
    publishglobject.h
    publishglrect.h
    publishglrenderer.h
    publishglscene.h
    publishgltextrenderer.h
    publishgltokenhighlight.h
    publishgltokenhighlighteffect.h
    publishgltokenhighlighthealthbar.h
    publishgltokenhighlightref.h
    publishgltransition.h
    publishswapoverlay.h
    publishtransitionsdialog.h
    publishwindow.h
    quickref.h
    quickrefdatawidget.h
    quickrefframe.h
    randommarketdialog.h
    remoteinputrouter.h
    ribbonframe.h
    ribbonframetext.h
    ribbonmain.h
    ribbontabaudio.h
    ribbontablegacy.h
    ribbontabbattle.h
    ribbontabbattlemap.h
    ribbontabbattleview.h
    ribbontabcampaign.h
    ribbontabfile.h
    ribbontabtext.h
    ribbontabtools.h
    ribbontabmap.h
    toolboxgroupframe.h
    controlgroupmanager.h
    flowlayout.h
    ribbontabworldmap.h
    rulefactory.h
    rulehealth.h
    rulehealth5e.h
    rulehealthdaggerheart.h
    ruleinitiative.h
    ruleinitiative2e.h
    ruleinitiative5e.h
    ruleinitiativegroup.h
    ruleinitiativegroupmonsters.h
    ruleinitiativenone.h
    ruleset.h
    scaledpixmap.h
    selectcombatantdialog.h
    selectitemdialog.h
    selectstringdialog.h
    selectzoom.h
    shareqrcode.h
    shareqrdialog.h
    sidepanelframe.h
    smoketestrunner.h
    soundboardframe.h
    soundboardgroup.h
    soundboardgroupframe.h
    soundboardtrack.h
    soundboardtrackframe.h
    spell.h
    spellbook.h
    spellbooktemplatedialog.h
    spellbookfactory.h
    spellslotlevelbutton.h
    spellslotradiobutton.h
    spellv2.h
    spellv2converter.h
    streamcapturegl.h
    streamencodervlc.h
    streamframepacer.h
    streamnetworkaddress.h
    tablecampaignlink.h
    tableplayerlist.h
    tableprotocol.h
    tableserver.h
    templatefactory.h
    templateframe.h
    templateobject.h
    templateobjectnotifier.h
    templatefieldformat.h
    intfieldkeyhandler.h
    templateresourcelayout.h
    textbrowsermargins.h
    texteditformatterframe.h
    texteditmargins.h
    textpublishdialog.h
    texttranslatedialog.h
    timeanddateframe.h
    tokeneditdialog.h
    tokeneditor.h
    undofowbase.h
    undofowfill.h
    undofowpath.h
    undofowpoint.h
    undofowpolygon.h
    undofowshape.h
    undobattle.h
    undolayer.h
    undocampaignobject.h
    undomarker.h
    undosupport.h
    undotextdocument.h
    unselectedellipse.h
    unselectedpixmap.h
    unselectedpolygon.h
    unselectedrect.h
    updatechecker.h
    videoplayer.h
    videoplayergl.h
    videoplayerglplayer.h
    videoplayerglscreenshot.h
    videoplayerglvideo.h
    videoplayerscreenshot.h
    welcomeframe.h
    whatsnewdialog.h
    whepproxy.h
    workspaceframe.h
    dmhstyle.h
    themediconengine.h

)

set(DMHELPER_FORMS
    aboutdialog.ui
    audioplaybackframe.ui
    audiotrackedit.ui
    battlecombatantwidget.ui
    battledialogeffectsettings.ui
    battledialogeffectsettingsfire.ui
    battledialogeffectsettingslight.ui
    battledialogeffectsettingsobjectvideo.ui
    battledialogeffectsettingssmoke.ui
    battledialogeffectsettingssparks.ui
    battledialoglogview.ui
    battleframe.ui
    bestiaryexportdialog.ui
    bestiaryfindtokendialog.ui
    bestiarypopulatetokensdialog.ui
    bestiarytemplatedialog.ui
    campaignnotesdialog.ui
    characterimportdialog.ui
    characterimportheroforgedialog.ui
    charactertemplateframe.ui
    clockframe.ui
    combatantdialog.ui
    combatantrolloverframe.ui
    combatantselectdialog.ui
    combatantgroupwidget.ui
    combatantwidgetbase.ui
    configurelockedgriddialog.ui
    countdownframe.ui
    countdownsubframe.ui
    customtableframe.ui
    dicerolldialog.ui
    dicerolldialogcombatants.ui
    dicerollframe.ui
    dmhwaitingdialog.ui
    dmscreentabwidget.ui
    emptycampaignframe.ui
    encountertextedit.ui
    expertisedialog.ui
    exportdialog.ui
    fearframe.ui
    globalsearchframe.ui
    helpdialog.ui
    initiativelistcombatantwidget.ui
    initiativelistdialog.ui
    initiativeeventwidget.ui
    itemselectdialog.ui
    layereffectsettings.ui
    layerfowsettings.ui
    layerframe.ui
    layerparticlesettings.ui
    layerseditdialog.ui
    layervideoeffectsettings.ui
    legaldialog.ui
    mainwindow.ui
    mapblankdialog.ui
    mapcolorizedialog.ui
    mapmanagerdialog.ui
    mapmarkerdialog.ui
    mapselectdialog.ui
    monsteractioneditdialog.ui
    monsteractionframe.ui
    networkshareframe.ui
    newcampaigndialog.ui
    newentrydialog.ui
    objectimportdialog.ui
    optionsdialog.ui
    overlayframe.ui
    overlayseditdialog.ui
    partycharactergridframe.ui
    partyframe.ui
    partyframecharacter.ui
    popupspreviewframe.ui
    presentupdatedialog.ui
    publishbuttonframe.ui
    publishbuttonribbon.ui
    publishtransitionsdialog.ui
    quickrefdatawidget.ui
    quickrefframe.ui
    randommarketdialog.ui
    ribbonframetext.ui
    ribbontabaudio.ui
    ribbontablegacy.ui
    ribbontabbattle.ui
    ribbontabbattlemap.ui
    ribbontabbattleview.ui
    ribbontabcampaign.ui
    ribbontabfile.ui
    ribbontabtext.ui
    ribbontabtools.ui
    ribbontabmap.ui
    toolboxgroupframe.ui
    ribbontabworldmap.ui
    selectcombatantdialog.ui
    selectitemdialog.ui
    selectstringdialog.ui
    selectzoom.ui
    shareqrdialog.ui
    soundboardframe.ui
    soundboardgroupframe.ui
    soundboardtrackframe.ui
    spellbooktemplatedialog.ui
    stagingpanelframe.ui
    textpublishdialog.ui
    texttranslatedialog.ui
    timeanddateframe.ui
    tokeneditdialog.ui
    welcomeframe.ui
    whatsnewdialog.ui
)

set(DMHELPER_RESOURCES
    resources.qrc
    tableviewer.qrc
)

# -------------------------------------------------
# Executable
# -------------------------------------------------
add_executable(DMHelper
    ${DMHELPER_SOURCES}
    ${DMHELPER_HEADERS}
    ${DMHELPER_FORMS}
    ${DMHELPER_RESOURCES}
)

# MediaMTX sidecar for Share on network (pinned, hash-verified download; Windows and macOS for now)
include(cmake/MediaMTX.cmake)
dmh_mediamtx_deploy(DMHelper)
target_compile_definitions(DMHelper PRIVATE DMH_MEDIAMTX_VERSION_STRING="${DMH_MEDIAMTX_VERSION}")

include(CTest)
if(BUILD_TESTING)
    add_test(NAME health-resources COMMAND DMHelper --health-resource-test --test-report "${CMAKE_CURRENT_BINARY_DIR}/health-resources.json")
    # Smoke fixture pack (testdata/smoke, not shipped); a timeout so a modal dialog can't hang the run
    set_tests_properties(health-resources PROPERTIES
        ENVIRONMENT "DMH_SMOKE_DATA=${CMAKE_CURRENT_SOURCE_DIR}/testdata/smoke"
        TIMEOUT 300)
endif()

# -------------------------------------------------
# Include paths
# -------------------------------------------------
target_include_directories(DMHelper PRIVATE
    ./
    ../../DMHelperShared/inc
    ../../DMHelperShared/src
)

# -------------------------------------------------
# Qt link libraries
# -------------------------------------------------
target_link_libraries(DMHelper PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Xml
    Qt6::Multimedia
    Qt6::MultimediaWidgets
    Qt6::OpenGL
    Qt6::OpenGLWidgets
    Qt6::Network
    Qt6::UiTools
    Qt6::WebSockets
)

# -------------------------------------------------
# Platform-specific configuration
# -------------------------------------------------
if (WIN32)
    target_compile_definitions(DMHelper PRIVATE WIN32)

    # Since VS 2022 17.10 std::mutex is constexpr-constructed, and an older msvcp140.dll on the
    # machine then crashes (0xC0000005) at the first lock. Keep the runtime-initialised mutex:
    # the ZIP distribution uses whatever C++ runtime is installed.
    if (MSVC)
        target_compile_definitions(DMHelper PRIVATE _DISABLE_CONSTEXPR_MUTEX_CONSTRUCTOR)
    endif()

    # DbgHelp provides MiniDumpWriteDump used by the crash handler
    target_link_libraries(DMHelper PRIVATE dbghelp)

    # /Zi in Release keeps full optimisation but emits a PDB so release/installed
    # crash minidumps can be symbolicated.
    target_compile_options(DMHelper PRIVATE
        $<$<CONFIG:Debug>:/FS>
        $<$<CONFIG:Release>:/O2>
        $<$<CONFIG:Release>:/Zi>
    )

    # /DEBUG makes the linker produce the PDB; /OPT:REF and /OPT:ICF restore the
    # size optimisations that /DEBUG would otherwise disable.
    target_link_options(DMHelper PRIVATE
        $<$<CONFIG:Release>:/DEBUG>
        $<$<CONFIG:Release>:/OPT:REF>
        $<$<CONFIG:Release>:/OPT:ICF>
    )

    # Windows icon — dmhelper.rc is compiled by rc.exe and embeds dmhelper.ico
    target_sources(DMHelper PRIVATE dmhelper.rc)
    set_target_properties(DMHelper PROPERTIES WIN32_EXECUTABLE TRUE)

    # VLC
    if (DMH_WINDOWS_ARCH STREQUAL "arm64")
        message(STATUS "Using ARM64 VLC")
        target_include_directories(DMHelper PRIVATE vlcArm64)
        target_link_directories(DMHelper PRIVATE vlcArm64)
    elseif (DMH_WINDOWS_ARCH STREQUAL "x64")
        message(STATUS "Using x64 VLC")
        target_include_directories(DMHelper PRIVATE vlc64)
        target_link_directories(DMHelper PRIVATE vlc64)
    elseif (CMAKE_SIZEOF_VOID_P EQUAL 4)
        message(STATUS "Using 32-bit VLC")
        target_include_directories(DMHelper PRIVATE vlc32)
        target_link_directories(DMHelper PRIVATE vlc32)
    else()
        message(STATUS "Using 64-bit VLC")
        target_include_directories(DMHelper PRIVATE vlc64)
        target_link_directories(DMHelper PRIVATE vlc64)
    endif()

    target_link_libraries(DMHelper PRIVATE libvlc)

    if (DMH_WINDOWS_ARCH STREQUAL "arm64")
        set(_dmh_preparebuilddirectory_script "${CMAKE_CURRENT_SOURCE_DIR}/preparebuilddirectory_msvcarm64.cmd")
    elseif (DMH_WINDOWS_ARCH STREQUAL "x64")
        set(_dmh_preparebuilddirectory_script "${CMAKE_CURRENT_SOURCE_DIR}/preparebuilddirectory_msvc64.cmd")
    elseif (CMAKE_SIZEOF_VOID_P EQUAL 4)
        set(_dmh_preparebuilddirectory_script "${CMAKE_CURRENT_SOURCE_DIR}/preparebuilddirectory_msvc32.cmd")
    else()
        set(_dmh_preparebuilddirectory_script "${CMAKE_CURRENT_SOURCE_DIR}/preparebuilddirectory_msvc64.cmd")
    endif()

    add_custom_command(TARGET DMHelper POST_BUILD
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        COMMAND cmd /c call "${_dmh_preparebuilddirectory_script}" "$<TARGET_FILE_DIR:DMHelper>"
        COMMENT "Preparing Windows runtime directory"
        VERBATIM
    )

elseif (APPLE)
    message(STATUS "Configuring macOS build")

    if (DMH_MACOS_ARCH STREQUAL "arm64" OR
        (DMH_MACOS_ARCH STREQUAL "" AND CMAKE_SYSTEM_PROCESSOR STREQUAL "arm64"))
        set(_dmh_macos_vlc_dir vlcMacArm)
        message(STATUS "Using arm64 VLC")
    else()
        set(_dmh_macos_vlc_dir vlcMac64)
        message(STATUS "Using x64 VLC")
    endif()

    target_compile_options(DMHelper PRIVATE
        $<$<CONFIG:Debug>:-g>
        $<$<CONFIG:Release>:-O2>
    )

    target_compile_definitions(DMHelper PRIVATE NDEBUG)

    target_include_directories(DMHelper PRIVATE "${_dmh_macos_vlc_dir}")
    target_link_directories(DMHelper PRIVATE "${_dmh_macos_vlc_dir}")
    target_link_libraries(DMHelper PRIVATE vlc)

    set_target_properties(DMHelper PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_ICON_FILE DMHelper.icns
    )

    set_source_files_properties(
        data/macimg/DMHelper.icns
        PROPERTIES MACOSX_PACKAGE_LOCATION Resources
    )
elseif (UNIX AND NOT APPLE)
    message(STATUS "Configuring Linux build")

    target_compile_options(DMHelper PRIVATE
        $<$<CONFIG:Debug>:-g>
        $<$<CONFIG:Release>:-O2>
    )

    # VLC (bundled VLC 4, matching Win/Mac)
    target_include_directories(DMHelper PRIVATE vlclinux)
    target_link_directories(DMHelper PRIVATE vlclinux)
    target_link_libraries(DMHelper PRIVATE vlc vlccore)
    target_link_options(DMHelper PRIVATE "LINKER:-rpath-link,${CMAKE_CURRENT_SOURCE_DIR}/vlclinux")

    # RPATH so the AppImage can find bundled libraries
    set_target_properties(DMHelper PROPERTIES
        INSTALL_RPATH "$ORIGIN/lib"
        BUILD_WITH_INSTALL_RPATH TRUE
    )
endif()

# -------------------------------------------------
# Common definitions
# -------------------------------------------------

target_compile_definitions(DMHelper PRIVATE
    $<$<CONFIG:Release>:NDEBUG>
)

# -------------------------------------------------
# Warnings
# -------------------------------------------------
if (MSVC)
    target_compile_options(DMHelper PRIVATE /W3)
else()
    target_compile_options(DMHelper PRIVATE -Wall -Wextra)
endif()
