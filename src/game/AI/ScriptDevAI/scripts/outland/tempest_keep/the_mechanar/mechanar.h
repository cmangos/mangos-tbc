/* This file is part of the ScriptDev2 Project. See AUTHORS file for Copyright information
 * This program is free software licensed under GPL version 2
 * Please see the included DOCS/LICENSE.TXT for more information */

#ifndef DEF_MECHANAR_H
#define DEF_MECHANAR_H

enum
{
    MAX_ENCOUNTER           = 6,

    TYPE_GYRO_KILL          = 0,
    TYPE_IRON_HAND          = 1,
    TYPE_CAPACITUS          = 2,
    TYPE_SEPETHREA          = 3,
    TYPE_BRIDGEEVENT        = 4,
    TYPE_PATHALEON          = 5,

    NPC_GYRO_KILL           = 19218,
    NPC_IRON_HAND           = 19710,
    NPC_LORD_CAPACITUS      = 19219,
    // NPC_SEPETHREA         = 19221,
    NPC_PATHALEON           = 19220,

    GO_MOARG_DOOR_1         = 184632,
    GO_MOARG_DOOR_2         = 184322,
    // GO_FACTORY_ELEVATOR  = 183788,
    GO_NETHERMANCER_DOOR    = 184449,
    GO_CACHE_OF_THE_LEGION  = 184465,
    GO_CACHE_OF_THE_LEGION_H= 184849,
};

class instance_mechanar : public ScriptedInstance, public TimerManager
{
    public:
        instance_mechanar(Map* pMap);

        void AddInstanceEvent(uint32 id, std::function<bool(Unit const*)> check, std::function<void()> successEvent);

        void Initialize() override;

        void OnPlayerEnter(Player* player) override;
        void OnObjectCreate(GameObject* go) override;
        void OnCreatureCreate(Creature* creature) override;
        void OnCreatureRespawn(Creature* creature) override;

        void OnCreatureDeath(Creature* creature) override;
        void OnCreatureGroupDespawn(CreatureGroup* group, Creature* creature) override;

        void SetData(uint32 type, uint32 data) override;
        uint32 GetData(uint32 uiType) const override;

        const char* Save() const override { return m_strInstData.c_str(); }
        void Load(const char* chrIn) override;

        void Update(const uint32 diff) override;

        void ShowChatCommands(ChatHandler* handler) override;
        void ExecuteChatCommand(ChatHandler* handler, char* args) override;

    private:
        uint32 m_auiEncounter[MAX_ENCOUNTER];
        std::string m_strInstData;
};

#endif
