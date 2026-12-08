#ifndef LEGACYMAPCONVERTER_H
#define LEGACYMAPCONVERTER_H

class CampaignObjectBase;
class Map;
class EncounterBattle;

// Maps are now battles without token layers. After a campaign (or an import) has been read and post-processed,
// convert() replaces every legacy Map in the tree with an EncounterBattle that has the same id, name, icon, tree
// position and children, the map's layers (moved, not copied, so their ids and any references to them stay valid),
// its markers, party icon and view settings. See dev/plans/prep-play-layout.md, "Legacy conversion".
//
// A map is only removed once its battle has been built and put in its place; a map that cannot be converted is
// left as it is and logged.
class LegacyMapConverter
{
public:
    // Returns the number of maps converted
    static int convert(CampaignObjectBase* root);

private:
    static EncounterBattle* convertMap(Map* map, CampaignObjectBase* root);
    static void moveLayers(Map* map, EncounterBattle* battle);
    static void moveMarkers(Map* map, EncounterBattle* battle);
    static void moveParty(Map* map, EncounterBattle* battle);
    static void replaceMapReferences(CampaignObjectBase* root, Map* map, EncounterBattle* battle);
};

#endif // LEGACYMAPCONVERTER_H
