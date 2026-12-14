/* This file is part of the ScriptDev2 Project. See AUTHORS file for Copyright information
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

/* ScriptData
SDName: Instance_Mechanar
SD%Complete: 70
SDComment: Elevator needs core support
SDCategory: Mechanar
EndScriptData */

#include "AI/ScriptDevAI/include/sc_common.h"
#include "mechanar.h"

enum MechanarActions
{
    MECHANAR_TRIGGER_BRIDGE_01,
    MECHANAR_TRIGGER_BRIDGE_02,
    MECHANAR_ACTION_MAX,
};

instance_mechanar::instance_mechanar(Map* map) : ScriptedInstance(map)
{
    Initialize();

    // Bridge part 1 trigger: X < 270, Y < -12, Z > 26.3
    auto posCheckTrigger01 = [](Unit const* unit) -> bool
    {
        return unit->GetPositionX() < 270.f && unit->GetPositionY() < -12.f && unit->GetPositionZ() > 26.3f;
    };

    auto successEvent01 = [&]()
    {
        if (SpawnGroup* wave01 = instance->GetSpawnManager().GetSpawnGroup("MECHANAR_BRIDGE_WAVE_01"))
            wave01->Spawn(true, true);
        if (GetData(TYPE_BRIDGEEVENT) != DONE)
            SetData(TYPE_BRIDGEEVENT, IN_PROGRESS);
    };

    // Bridge part 2 trigger: X < 155, Y > 2.5, Z > 24.5
    // Second bridge trigger is independent of waves 01-03
    auto posCheckTrigger02 = [](Unit const* unit) -> bool
    {
        return unit->GetPositionX() < 155.f && unit->GetPositionY() > 2.5f && unit->GetPositionZ() > 24.5f;
    };

    auto successEvent02 = [&]()
    {
        if (SpawnGroup* wave04 = instance->GetSpawnManager().GetSpawnGroup("MECHANAR_BRIDGE_WAVE_04"))
            wave04->Spawn(true, true);
    };

    AddInstanceEvent(MECHANAR_TRIGGER_BRIDGE_01, posCheckTrigger01, successEvent01);
    AddInstanceEvent(MECHANAR_TRIGGER_BRIDGE_02, posCheckTrigger02, successEvent02);
}

void instance_mechanar::AddInstanceEvent(uint32 id, std::function<bool(Unit const*)> check, std::function<void()> successEvent)
{
    AddCustomAction(id, false, [instance = this->instance, check = check, successEvent = successEvent, id, this]()
    {
        for (const auto& data : instance->GetPlayers())
        {
            if (data.getSource()->IsGameMaster())
                continue;

            if (check(data.getSource()))
            {
                successEvent();
                return;
            }
        }
        ResetTimer(id, 1000);
    });
}

void instance_mechanar::Initialize()
{
    memset(&m_auiEncounter, 0, sizeof(m_auiEncounter));
}

void instance_mechanar::OnPlayerEnter(Player* player)
{
    // Check encounter states
    if (GetData(TYPE_SEPETHREA) != DONE || GetData(TYPE_BRIDGEEVENT) != DONE || GetData(TYPE_PATHALEON) == DONE)
        return;

    // Check if already summoned
    if (GetSingleCreatureFromStorage(NPC_PATHALEON, true))
        return;

    if (SpawnGroup* pathaleon = instance->GetSpawnManager().GetSpawnGroup("MECHANAR_PATHALEON"))
        pathaleon->Spawn(true, false);
}

void instance_mechanar::OnCreatureCreate(Creature* creature)
{
    switch (creature->GetEntry())
    {
        case NPC_PATHALEON:
            m_npcEntryGuidStore[creature->GetEntry()] = creature->GetObjectGuid();
            break;
    }
}

void instance_mechanar::OnCreatureRespawn(Creature* creature)
{
    if (creature->HasStringId("MECHANAR_PATHALEON"))
        SetData(TYPE_BRIDGEEVENT, DONE);
}

void instance_mechanar::OnCreatureGroupDespawn(CreatureGroup* creatureGroup, Creature* /*creature*/)
{
    if (creatureGroup->HasStringId("MECHANAR_BRIDGE_WAVE_01"))
        if (SpawnGroup* wave02 = instance->GetSpawnManager().GetSpawnGroup("MECHANAR_BRIDGE_WAVE_02"))
            wave02->Spawn(true, true);

    if (creatureGroup->HasStringId("MECHANAR_BRIDGE_WAVE_02"))
        if (SpawnGroup* wave03 = instance->GetSpawnManager().GetSpawnGroup("MECHANAR_BRIDGE_WAVE_03"))
            wave03->Spawn(true, true);

    if (creatureGroup->HasStringId("MECHANAR_BRIDGE_WAVE_04"))
        if (SpawnGroup* wave05 = instance->GetSpawnManager().GetSpawnGroup("MECHANAR_BRIDGE_WAVE_05"))
            wave05->Spawn(true, true);

    if (creatureGroup->HasStringId("MECHANAR_BRIDGE_WAVE_05"))
        if (SpawnGroup* wave06 = instance->GetSpawnManager().GetSpawnGroup("MECHANAR_BRIDGE_WAVE_06"))
            wave06->Spawn(true, true);

    if (creatureGroup->HasStringId("MECHANAR_BRIDGE_WAVE_06") && GetData(TYPE_PATHALEON) != DONE)
        if (SpawnGroup* pathaleon = instance->GetSpawnManager().GetSpawnGroup("MECHANAR_PATHALEON"))
            pathaleon->Spawn(true, false);
}

void instance_mechanar::OnObjectCreate(GameObject* go)
{
    switch (go->GetEntry())
    {
        case GO_MOARG_DOOR_1:
            if (m_auiEncounter[TYPE_GYRO_KILL] == DONE)
                go->SetGoState(GO_STATE_ACTIVE);
            break;
        case GO_MOARG_DOOR_2:
            if (m_auiEncounter[TYPE_IRON_HAND] == DONE)
                go->SetGoState(GO_STATE_ACTIVE);
            break;
        case GO_NETHERMANCER_DOOR:
        case GO_CACHE_OF_THE_LEGION:
            break;
        default:
            return;
    }
    m_goEntryGuidStore[go->GetEntry()] = go->GetObjectGuid();
}

void instance_mechanar::SetData(uint32 type, uint32 data)
{
    switch (type)
    {
        case TYPE_GYRO_KILL:
            if (data == DONE)
                DoUseDoorOrButton(GO_MOARG_DOOR_1);
            m_auiEncounter[type] = data;
            break;
        case TYPE_IRON_HAND:
            if (data == DONE)
                DoUseDoorOrButton(GO_MOARG_DOOR_2);
            m_auiEncounter[type] = data;
            break;
        case TYPE_CAPACITUS:
            m_auiEncounter[type] = data;
            break;
        case TYPE_SEPETHREA:
            m_auiEncounter[type] = data;
            DoUseDoorOrButton(GO_NETHERMANCER_DOOR);
            break;
        case TYPE_BRIDGEEVENT:
            m_auiEncounter[type] = data;
            break;
        case TYPE_PATHALEON:
            m_auiEncounter[type] = data;
            break;
    }

    if (data == TYPE_GYRO_KILL || data == TYPE_IRON_HAND)
        if (GetData(TYPE_GYRO_KILL) == DONE && GetData(TYPE_IRON_HAND) == DONE)
            if (GameObject* chest = GetSingleGameObjectFromStorage(instance->IsRegularDifficulty() ? GO_CACHE_OF_THE_LEGION : GO_CACHE_OF_THE_LEGION_H))
                if (Player* player = GetPlayerInMap(false, false))
                    chest->GenerateLootFor(player);

    if (data == DONE)
    {
        OUT_SAVE_INST_DATA;

        std::ostringstream saveStream;

        saveStream << m_auiEncounter[0] << " " << m_auiEncounter[1] << " " << m_auiEncounter[2] << " "
                   << m_auiEncounter[3] << " " << m_auiEncounter[4] << " " << m_auiEncounter[5];

        m_strInstData = saveStream.str();

        SaveToDB();
        OUT_SAVE_INST_DATA_COMPLETE;
    }
}

uint32 instance_mechanar::GetData(uint32 type) const
{
    if (type < MAX_ENCOUNTER)
        return m_auiEncounter[type];

    return 0;
}

void instance_mechanar::Load(const char* chrIn)
{
    if (!chrIn)
    {
        OUT_LOAD_INST_DATA_FAIL;
        return;
    }

    OUT_LOAD_INST_DATA(chrIn);

    std::istringstream loadStream(chrIn);
    loadStream >> m_auiEncounter[0] >> m_auiEncounter[1] >> m_auiEncounter[2] >> m_auiEncounter[3]
               >> m_auiEncounter[4] >> m_auiEncounter[5];

    for (uint32& i : m_auiEncounter)
    {
        if (i == IN_PROGRESS)
            i = NOT_STARTED;
    }

    OUT_LOAD_INST_DATA_COMPLETE;
}

void instance_mechanar::OnCreatureDeath(Creature* creature)
{
    switch (creature->GetEntry())
    {
        case NPC_GYRO_KILL:      SetData(TYPE_GYRO_KILL, DONE); break;
        case NPC_IRON_HAND:      SetData(TYPE_IRON_HAND, DONE); break;
        case NPC_LORD_CAPACITUS: SetData(TYPE_CAPACITUS, DONE); break;
    }
}

void instance_mechanar::Update(const uint32 diff)
{
    UpdateTimers(diff);
}

void instance_mechanar::ShowChatCommands(ChatHandler* handler)
{
    handler->SendSysMessage("This instance supports the following commands: resetgauntlet");
}

void instance_mechanar::ExecuteChatCommand(ChatHandler* handler, char* args)
{
    char* result = handler->ExtractLiteralArg(&args);
    if (!result)
        return;
    std::string val = result;
    if (val == "resetgauntlet")
    {
        SetData(TYPE_BRIDGEEVENT, NOT_STARTED);
        ResetTimer(MECHANAR_TRIGGER_BRIDGE_01, 1000);
        ResetTimer(MECHANAR_TRIGGER_BRIDGE_02, 1000);
    }
}

enum
{
    SPELL_CHARGED_ARCANE_MISSILE = 35012,
    SPELL_CHARGED_ARCANE_MISSILE_H = 38941,
    SPELL_PATROLLER_ARCANE_EXPLOSION = 35014,
    SPELL_PATROLLER_ARCANE_EXPLOSION_H = 39348,
};

// 35012, 38941 - Charged Arcane Missile
struct ChargedArcaneMissile : public SpellScript
{
    void OnHit(Spell* spell, SpellMissInfo missInfo) const override
    {
        if (missInfo != SPELL_MISS_NONE)
            return;

        if (Unit* target = spell->GetUnitTarget())
        {
            if (spell->m_spellInfo->Id == SPELL_CHARGED_ARCANE_MISSILE)
                target->CastSpell(nullptr, SPELL_PATROLLER_ARCANE_EXPLOSION, TRIGGERED_OLD_TRIGGERED);
            else if (spell->m_spellInfo->Id == SPELL_CHARGED_ARCANE_MISSILE_H)
                target->CastSpell(nullptr, SPELL_PATROLLER_ARCANE_EXPLOSION_H, TRIGGERED_OLD_TRIGGERED);
        }
    }
};

void AddSC_instance_mechanar()
{
    Script* pNewScript = new Script;
    pNewScript->Name = "instance_mechanar";
    pNewScript->GetInstanceData = &GetNewInstanceScript<instance_mechanar>;
    pNewScript->RegisterSelf();

    RegisterSpellScript<ChargedArcaneMissile>("spell_charged_arcane_missile");
}
