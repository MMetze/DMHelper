#ifndef DMCONSTANTS_H
#define DMCONSTANTS_H

#include <Qt>
#include <QPoint>
#include <QPointF>

// Uncomment this to include network (client/server) support
//#define INCLUDE_NETWORK_SUPPORT

// Uncomment this to make sure shapes (for effects) do indeed show their selection boxes. Does not include pixmaps
#define SHOW_UNSELECTED_SHAPE_SELECTION

namespace DMHelper
{
    enum CampaignType
    {
        CampaignType_Base = 0,
        CampaignType_Campaign,
        CampaignType_Party,
        CampaignType_Combatant,
        CampaignType_Map,
        CampaignType_Text,
        CampaignType_Battle,
        CampaignType_BattleContent,
        CampaignType_ScrollingText,
        CampaignType_AudioTrack,
        CampaignType_WelcomeScreen,
        CampaignType_LayerScene,
        CampaignType_LinkedText,
        CampaignType_BattleContentCombatant,
        CampaignType_BattleContentEffect,
        CampaignType_Ruleset,
        CampaignType_Media, // Note: For identification only, Media are implemented as simplified Maps

        CampaignType_Placeholder = 0xffff
    };

    enum BattleEvent
    {
        BattleEvent_Blank = 0,
        BattleEvent_NewRound,
        BattleEvent_Damage,
        BattleEvent_ResetResources
    };

    enum ActionType
    {
        ActionType_Base = -1,
        ActionType_Fill,
        ActionType_Path,
        ActionType_Point,
        ActionType_SetMarker,
        ActionType_Rect,
        ActionType_Line,
        ActionType_Ellipse,
        ActionType_Polygon,
        ActionType_Text
    };

    enum DrawToolType
    {
        DrawToolType_Path = 0,
        DrawToolType_Line,
        DrawToolType_Rect,
        DrawToolType_Ellipse,
        DrawToolType_Text,
        DrawToolType_Eraser
    };

    enum CombatantType
    {
        CombatantType_Base = 0,
        CombatantType_Character,
        CombatantType_Monster,
        CombatantType_Reference     // In-battle reference to an NPC/Character
        ,
        CombatantType_InitiativeEvent // Synthetic placeholder triggered at a fixed initiative count
    };

    enum CombatantSize
    {
        CombatantSize_Unknown = 0,
        CombatantSize_Tiny,
        CombatantSize_Small,
        CombatantSize_Medium,
        CombatantSize_Large,
        CombatantSize_Huge,
        CombatantSize_Gargantuan,
        CombatantSize_Colossal
    };

    enum XPThreshold
    {
        XPThreshold_Easy = 0,
        XPThreshold_Medium,
        XPThreshold_Hard,
        XPThreshold_Deadly
    };

    enum TreeType
    {
        TreeType_Campaign = 0,
        TreeType_Notes,
        TreeType_Party_Title,
        TreeType_Character,
        TreeType_Adventure_Title,
        TreeType_Adventure,
        TreeType_Encounter_Title,
        TreeType_Encounter,
        TreeType_World,
        TreeType_Settings_Title,
        TreeType_Map_Title,
        TreeType_Map,
        TreeType_People_Title,
        TreeType_NPC,
        TreeType_AudioTrack
    };

    enum EditMode
    {
        EditMode_FoW = 0,
        EditMode_Edit,
        EditMode_Move,
        EditMode_ZoomSelect,
        EditMode_Distance,
        EditMode_FreeDistance,
        EditMode_CameraEdit,
        EditMode_CameraSelect,
        EditMode_Pointer,

        EditMode_Count
    };

    enum BrushType
    {
        BrushType_Circle = 0,
        BrushType_Square,
        BrushType_Select,
        BrushType_Polygon,

        BrushType_Count
    };

    enum BattleDialog_Z
    {
        BattleDialog_Z_Background = 10000,
        BattleDialog_Z_Grid = 10001,
        BattleDialog_Z_Camera = 10002,
        BattleDialog_Z_BackHighlight = 10003,
        BattleDialog_Z_Combatant = 10004,
        BattleDialog_Z_SelectedCombatant = 10005,
        BattleDialog_Z_FrontHighlight = 10006,
        BattleDialog_Z_Overlay = 10007
    };

    enum BattleFrameStates
    {
        BattleFrameState_CombatantEdit = 0,
        BattleFrameState_ZoomSelect,
        BattleFrameState_CameraSelect,
        BattleFrameState_CameraEdit,
        BattleFrameState_Distance,
        BattleFrameState_FreeDistance,
        BattleFrameState_Pointer,
        BattleFrameState_FoWSelect,
        BattleFrameState_FoWEdit,
        BattleFrameState_MapMove,
        BattleFrameState_Draw
    };

    enum AudioType
    {
        AudioType_Unknown = -1,
        AudioType_File = 0,
        AudioType_Syrinscape,
        AudioType_Youtube,
        AudioType_SyrinscapeOnline
    };

    enum InitiativeType
    {
        InitiativeType_None = 0,
        InitiativeType_Image,
        InitiativeType_ImageName,
        InitiativeType_ImagePCNames
    };

    enum WorkspaceMode
    {
        WorkspaceMode_Prep = 0,
        WorkspaceMode_Play
    };

    // Light or dark colours (Options, General); the values are stored and match the Options drop-down order
    enum Appearance
    {
        Appearance_System = 0,
        Appearance_Light,
        Appearance_Dark
    };

    enum SidePanelState
    {
        SidePanelState_Collapsed = 0,
        SidePanelState_Overlay,
        SidePanelState_Pinned
    };

    enum CombatantTokenType
    {
        CombatantTokenType_None = 0,
        CombatantTokenType_MonstersOnly,
        CombatantTokenType_CharactersOnly,
        CombatantTokenType_CharactersAndMonsters
    };

    enum TokenHealthBarMode
    {
        TokenHealthBarMode_Off = 0,
        TokenHealthBarMode_DMViewOnly,
        TokenHealthBarMode_BothViews
    };

    // How the player's window changes from the published content to the next one
    enum PublishTransition
    {
        PublishTransition_None = 0,
        PublishTransition_Crossfade,
        PublishTransition_FadeThroughBlack,
        PublishTransition_Wipe
    };

    enum MovementType
    {
        MovementType_None = 0,
        MovementType_Distance,
        MovementType_Range
    };

    enum LayerType
    {
        LayerType_Unknown = -1,
        LayerType_Image = 0,
        LayerType_Fow,
        LayerType_Grid,
        LayerType_Tokens,
        LayerType_Reference,
        LayerType_Video,
        LayerType_VideoEffect,
        LayerType_Blank,
        LayerType_Effect,
        LayerType_Draw,
        LayerType_Particle,
    };

    enum OverlayType
    {
        OverlayType_Unknown = -1,
        OverlayType_Fear = 0,
        OverlayType_Counter,
        OverlayType_Timer,
    };

    enum FileType
    {
        FileType_Unknown = 0,
        FileType_Text,
        FileType_HTML,
        FileType_Markdown,
        FileType_Image,
        FileType_Video,
        FileType_Audio,
        FileType_Directory
    };

    enum TransparentType
    {
        TransparentType_None = 0,
        TransparentType_RedChannel,
        TransparentType_GreenChannel,
        TransparentType_BlueChannel,
        TransparentType_TransparentColor
    };

    const int TreeItemData_Type = Qt::UserRole + 1;
    const int TreeItemData_ID = Qt::UserRole + 2;
    const int TreeItemData_Object = Qt::UserRole + 3;

    const QPointF INVALID_POINT = QPointF(-1.0, -1.0);

    const int CHARACTER_WIDGET_HEIGHT = 20;
    const int CHARACTER_ICON_WIDTH = CHARACTER_WIDGET_HEIGHT * 4 / 3;
    const int CHARACTER_ICON_HEIGHT = CHARACTER_WIDGET_HEIGHT * 2;

    const int STARTING_GRID_SCALE = 100;
    const int DEFAULT_GRID_COUNT = 25;

    const int CURSOR_SIZE = 70; // increased, was 30

    const int ANIMATION_TIMER_DURATION = 25;
    const int ANIMATION_TIMER_PREVIEW = 5000;
    const int ANIMATION_TIMER_PREVIEW_FRAMES = ANIMATION_TIMER_PREVIEW / ANIMATION_TIMER_DURATION;

    const int PUBLISH_TRANSITION_DEFAULT_MS = 500;
    const int PUBLISH_TRANSITION_MIN_MS = 100;
    const int PUBLISH_TRANSITION_MAX_MS = 5000;

    const int XPThresholds[4][20] = {
        { 25,  50,  75, 125,  250,  300,  350,  450,  550,  600,  800, 1000, 1100, 1250, 1400, 1600, 2000, 2100,  2400,  2800},
        { 50, 100, 150, 250,  500,  600,  750,  900, 1100, 1200, 1600, 2000, 2200, 2500, 2800, 3200, 3900, 4200,  4900,  5700},
        { 75, 150, 225, 375,  750,  900, 1100, 1400, 1600, 1900, 2400, 3000, 3400, 3800, 4300, 4800, 5900, 6300,  7300,  8500},
        {100, 200, 400, 500, 1100, 1400, 1700, 2100, 2400, 2800, 3600, 4500, 5100, 5700, 6400, 7200, 8800, 9500, 10900, 12700}
    };

    const int XPProgression[20] = {
        0, 300, 900, 2700, 6500, 14000, 23000, 34000, 48000, 64000, 85000, 100000, 120000, 140000, 165000, 195000, 225000, 265000, 305000, 355000
    };

    const int ProficiencyProgression[20] = {
        2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 6, 6, 6, 6
    };
}

#endif // DMCONSTANTS_H
