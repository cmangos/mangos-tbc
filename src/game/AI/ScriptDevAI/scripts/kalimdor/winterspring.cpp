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
SDName: Winterspring
SD%Complete: 100
SDComment: Quest support: 4901.
SDCategory: Winterspring
EndScriptData */

/* ContentData
npc_ranshalla
EndContentData */

#include "AI/ScriptDevAI/include/sc_common.h"
#include "AI/ScriptDevAI/base/escort_ai.h"

/*######
# npc_ranshalla
####*/

enum
{
    SPELL_LIGHT_TORCH           = 18953,        // channeled spell by Ranshalla while waiting for the torches / altar
    SPELL_RANSHALLA_DESPAWN     = 18954,

    NPC_RANSHALLA               = 10300,

    GO_ELUNE_ALTAR              = 177404,

    QUEST_GUARDIANS_ALTAR       = 4901,

    SAY_AFTER_TORCH_1           = 7410,
    SAY_AFTER_TORCH_2           = 7411,
    SAY_AFTER_TORCH_3           = 7364,
    SAY_AFTER_ALTAR             = 7412,
    SAY_ESCORT_FINISH_1         = 7434,
    SAY_ESCORT_FINISH_2         = 7435,
    SAY_ESCORT_FAIL             = 7363,

    RANSHALLA_ESCORT_PATH       = 18015,
};


enum RanshallaActions
{
    RANSHALLA_MOVEMENT_DELAY,
    RANSHALLA_FINISH,
    RANSHALLA_ACTION_MAX,
};

struct npc_ranshallaAI : public npc_escortAI
{
    npc_ranshallaAI(Creature* creature) : npc_escortAI(creature, RANSHALLA_ACTION_MAX)
    {
        AddCustomAction(RANSHALLA_MOVEMENT_DELAY, true, [&](){ DoContinueWaypoint(); });
        AddCustomAction(RANSHALLA_FINISH, true, [&](){ DoFinishQuest(); });
        Reset();
    }


    void Reset() override
    {
    }

    void CorpseRemoved(uint32& /*respawnDelay*/) override
    {
        if (HasEscortState(STATE_ESCORT_ESCORTING))
        {
            // Despawn Priestess of Elune, Guardian of Elune and Voice of Elune if alive
            if (std::vector<Creature*> const* ranshallaNpcs = m_creature->GetMap()->GetCreatures("RANSHALLA_EVENT_NPCS"))
            {
                for (Creature* creature : *ranshallaNpcs)
                    if (creature->IsAlive())
                        creature->ForcedDespawn();
            }
            // Also despawn all Gameobjects if spawned
            if (std::vector<GameObject*> const* ranshallaObjects = m_creature->GetMap()->GetGameObjects("RANSHALLA_EVENT_GOBJECTS"))
            {
                for (GameObject* gobjects : *ranshallaObjects)
                    gobjects->ForcedDespawn();
            }

            // Reset the altar in case the event was aborted
            if (GameObject* altar = GetClosestGameObjectWithEntry(m_creature, GO_ELUNE_ALTAR, 100.0f))
            {
                altar->ResetDoorOrButton();
                altar->SetFlag(GAMEOBJECT_FLAGS, GO_FLAG_NO_INTERACT);
            }
        }
    }

    // Called when the player activates the torch / altar
    void DoContinueEscort(bool isAltarWaypoint = false)
    {
        if (m_creature->HasAura(SPELL_LIGHT_TORCH))
        {
            if (isAltarWaypoint)
                DoBroadcastText(SAY_AFTER_ALTAR, m_creature);
            else
            {
                switch (urand(0, 2))
                {
                    case 0: DoBroadcastText(SAY_AFTER_TORCH_1, m_creature); break;
                    case 1: DoBroadcastText(SAY_AFTER_TORCH_2, m_creature); break;
                    case 2: DoBroadcastText(SAY_AFTER_TORCH_3, m_creature); break;
                }
            }
            ResetTimer(RANSHALLA_MOVEMENT_DELAY, 2000);
        }
    }

    void DoContinueWaypoint()
    {
        m_creature->InterruptNonMeleeSpells(false);
        SetEscortPaused(false);
    }

    void DoFinishQuest()
    {
        if (GameObject* altar = GetClosestGameObjectWithEntry(m_creature, GO_ELUNE_ALTAR, 20.0f))
            m_creature->SetFacingToObject(altar);

        m_creature->SetStandState(UNIT_STAND_STATE_KNEEL);
        DoBroadcastText(SAY_ESCORT_FINISH_2, m_creature);

        if (Player* player = GetPlayerForEscort())
            player->RewardPlayerAndGroupAtEventExplored(QUEST_GUARDIANS_ALTAR, m_creature);

        m_creature->ForcedDespawn(30000);
    }

    void SpellHit(Unit* /*caster*/, const SpellEntry* spell) override
    {
        // If Ranshalla cast the torch lightening spell for too long she will trigger SPELL_RANSHALLA_DESPAWN (quest failed and despawn)
        if (spell->Id == SPELL_RANSHALLA_DESPAWN)
        {
            DoBroadcastText(SAY_ESCORT_FAIL, m_creature);
            FailQuestForPlayerAndGroup();
            m_creature->ForcedDespawn();
        }
    }

    void WaypointReached(uint32 uiPointId) override
    {
        switch (uiPointId)
        {
            case 44:
                SetEscortPaused(true);
                if (Player* player = GetPlayerForEscort())
                {
                    m_creature->SetFacingToObject(player);
                    DoBroadcastText(SAY_ESCORT_FINISH_1, m_creature, player);
                }
                ResetTimer(RANSHALLA_FINISH, 3000);
                break;
        }
    }
};

bool QuestAccept_npc_ranshalla(Player* player, Creature* creature, const Quest* quest)
{
    if (quest->GetQuestId() == QUEST_GUARDIANS_ALTAR)
    {
        creature->SetFactionTemporary(FACTION_ESCORT_A_NEUTRAL_PASSIVE, TEMPFACTION_RESTORE_RESPAWN);

        if (npc_ranshallaAI* escortAI = dynamic_cast<npc_ranshallaAI*>(creature->AI()))
            escortAI->Start(false, player, quest, false, false, RANSHALLA_ESCORT_PATH);

        return true;
    }

    return false;
}

bool GOUse_go_elune_fire(Player* /*player*/, GameObject* go)
{
    // Check if we are using the torches or the altar
    bool isAltar = false;

    if (go->GetEntry() == GO_ELUNE_ALTAR)
        isAltar = true;

    if (Creature* pRanshalla = GetClosestCreatureWithEntry(go, NPC_RANSHALLA, 10.0f))
    {
        if (npc_ranshallaAI* escortAI = dynamic_cast<npc_ranshallaAI*>(pRanshalla->AI()))
            escortAI->DoContinueEscort(isAltar);
    }

    return false;
}

enum
{
    SPELL_FOOLS_PLIGHT              = 23504,

    SPELL_DEMONIC_FRENZY            = 23257,
    SPELL_DEMONIC_DOOM              = 23298,
    SPELL_STINGING_TRAUMA           = 23299,

    EMOTE_POISON                    = -1001251,

    NPC_ARTORIUS_THE_AMIABLE        = 14531,
    NPC_ARTORIUS_THE_DOOMBRINGER    = 14535,
    NPC_THE_CLEANER                 = 14503,

    QUEST_STAVE_OF_THE_ANCIENTS     = 7636
};

#define GOSSIP_ITEM                 "Show me your real face, demon."

/*######
## npc_artorius_the_amiable
######*/

/*######
## npc_artorius_the_doombringer
######*/

struct npc_artoriusAI : public ScriptedAI
{
    npc_artoriusAI(Creature* pCreature) : ScriptedAI(pCreature)
    {
        m_bTransform = false;
        m_uiDespawn_Timer = 0;
        Reset();
    }

    uint32 m_uiTransform_Timer;
    uint32 m_uiTransformEmote_Timer;
    bool m_bTransform;

    ObjectGuid m_hunterGuid;
    uint32 m_uiDemonic_Doom_Timer;
    uint32 m_uiDemonic_Frenzy_Timer;
    uint32 m_uiDespawn_Timer;

    void Reset() override
    {
        switch (m_creature->GetEntry())
        {
            case NPC_ARTORIUS_THE_AMIABLE:
                m_creature->SetRespawnDelay(35 * MINUTE);
                m_creature->SetRespawnTime(35 * MINUTE);
                m_creature->NearTeleportTo(7909.71f, -4598.67f, 710.008f, 0.606013f);
                if (m_creature->GetMotionMaster()->GetCurrentMovementGeneratorType() != WAYPOINT_MOTION_TYPE)
                {
                    m_creature->SetDefaultMovementType(WAYPOINT_MOTION_TYPE);
                    m_creature->GetMotionMaster()->Initialize();
                }

                m_creature->SetUInt32Value(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);

                m_uiTransform_Timer = 10000;
                m_uiTransformEmote_Timer = 5000;
                m_bTransform = false;
                m_uiDespawn_Timer = 0;
                break;
            case NPC_ARTORIUS_THE_DOOMBRINGER:
                if (!m_uiDespawn_Timer)
                    m_uiDespawn_Timer = 20 * MINUTE*IN_MILLISECONDS;

                m_hunterGuid.Clear();
                m_uiDemonic_Doom_Timer = 7500;
                m_uiDemonic_Frenzy_Timer = urand(5000, 8000);
                break;
        }
    }

    /** Artorius the Amiable */
    void Transform()
    {
        m_creature->UpdateEntry(NPC_ARTORIUS_THE_DOOMBRINGER);
        Reset();
    }

    void BeginEvent(ObjectGuid playerGuid)
    {
        m_hunterGuid = playerGuid;
        m_creature->GetMotionMaster()->Clear(false);
        m_creature->GetMotionMaster()->MoveIdle();
        m_creature->SetUInt32Value(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_NONE);
        m_bTransform = true;
    }

    /** Artorius the Doombringer */
    void Aggro(Unit* pWho) override
    {
        if (pWho->getClass() == CLASS_HUNTER && (m_hunterGuid.IsEmpty() || m_hunterGuid == pWho->GetObjectGuid()))
        {
            m_hunterGuid = pWho->GetObjectGuid();
        }
        else
            DemonDespawn();
    }

    void JustDied(Unit* /*pKiller*/) override
    {
        uint32 m_respawn_delay_Timer = 2 * HOUR;
        m_creature->SetRespawnDelay(m_respawn_delay_Timer);
        m_creature->SetRespawnTime(m_respawn_delay_Timer);
        m_creature->SaveRespawnTime();
    }

    void DemonDespawn(bool triggered = true)
    {
        m_creature->SetRespawnDelay(15 * MINUTE);
        m_creature->SetRespawnTime(15 * MINUTE);
        m_creature->SaveRespawnTime();

        if (triggered)
        {
            Creature* pCleaner = m_creature->SummonCreature(NPC_THE_CLEANER, m_creature->GetPositionX(), m_creature->GetPositionY(), m_creature->GetPositionZ(), m_creature->GetAngle(m_creature), TEMPSPAWN_DEAD_DESPAWN, 20 * MINUTE*IN_MILLISECONDS);
            if (pCleaner)
            {
                ThreatList const& tList = m_creature->getThreatManager().getThreatList();

                for (auto itr : tList)
                {
                    if (Unit* pUnit = m_creature->GetMap()->GetUnit(itr->getUnitGuid()))
                    {
                        if (pUnit->IsAlive())
                            pCleaner->AI()->AttackStart(pUnit);
                    }
                }
            }
        }

        m_creature->ForcedDespawn();
    }

    void SpellHit(Unit* /*pCaster*/, const SpellEntry* pSpell) override
    {
        if (pSpell->Id == 13555 || pSpell->Id == 25295)             // Serpent Sting (Rank 8 or Rank 9)
        {
            if (DoCastSpellIfCan(m_creature, SPELL_STINGING_TRAUMA, CAST_TRIGGERED) == CAST_OK)
                DoScriptText(EMOTE_POISON, m_creature);
        }
    }

    void UpdateAI(const uint32 uiDiff) override
    {
        /** Artorius the Amiable */
        if (m_bTransform)
        {
            if (m_uiTransformEmote_Timer)
            {
                if (m_uiTransformEmote_Timer <= uiDiff)
                {
                    m_creature->HandleEmote(EMOTE_ONESHOT_ROAR);
                    m_uiTransformEmote_Timer = 0;
                }
                else
                    m_uiTransformEmote_Timer -= uiDiff;
            }

            if (m_uiTransform_Timer < uiDiff)
            {
                m_bTransform = false;
                Transform();
            }
            else
                m_uiTransform_Timer -= uiDiff;
        }

        /** Artorius the Doombringer */
        if (m_uiDespawn_Timer)
        {
            if (m_uiDespawn_Timer <= uiDiff)
            {
                if (m_creature->IsAlive() && !m_creature->IsInCombat())
                    DemonDespawn(false);
            }
            else
                m_uiDespawn_Timer -= uiDiff;
        }

        if (!m_creature->SelectHostileTarget() || !m_creature->GetVictim())
            return;

        if (m_creature->getThreatManager().getThreatList().size() > 1)
            DemonDespawn();

        if (m_uiDemonic_Frenzy_Timer < uiDiff)
        {
            if (DoCastSpellIfCan(m_creature, SPELL_DEMONIC_FRENZY) == CAST_OK)
                m_uiDemonic_Frenzy_Timer = urand(15000, 20000);
        }
        else
            m_uiDemonic_Frenzy_Timer -= uiDiff;

        if (m_uiDemonic_Doom_Timer < uiDiff)
        {
            m_uiDemonic_Doom_Timer = 7500;
            // only attempt to cast this once every 7.5 seconds to give the hunter some leeway
            // LOWER max range for lag...
            if (m_creature->IsWithinDistInMap(m_creature->GetVictim(), 25))
                DoCastSpellIfCan(m_creature->GetVictim(), SPELL_DEMONIC_DOOM);
        }
        else
            m_uiDemonic_Doom_Timer -= uiDiff;

        DoMeleeAttackIfReady();
    }
};

bool GossipHello_npc_artorius(Player* pPlayer, Creature* pCreature)
{
    if (pPlayer->GetQuestStatus(QUEST_STAVE_OF_THE_ANCIENTS) == QUEST_STATUS_INCOMPLETE)
        pPlayer->ADD_GOSSIP_ITEM(0, GOSSIP_ITEM, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF);

    pPlayer->SEND_GOSSIP_MENU(pPlayer->GetGossipTextId(pCreature), pCreature->GetObjectGuid());
    return true;
}

bool GossipSelect_npc_artorius(Player* pPlayer, Creature* pCreature, uint32 /*uiSender*/, uint32 /*uiAction*/)
{
    pPlayer->CLOSE_GOSSIP_MENU();
    ((npc_artoriusAI*)pCreature->AI())->BeginEvent(pPlayer->GetObjectGuid());
    return true;
}

UnitAI* GetAI_npc_artorius(Creature* pCreature)
{
    return new npc_artoriusAI(pCreature);
}

void AddSC_winterspring()
{
    Script* pNewScript = new Script;
    pNewScript->Name = "npc_ranshalla";
    pNewScript->GetAI = &GetNewAIInstance<npc_ranshallaAI>;
    pNewScript->pQuestAcceptNPC = &QuestAccept_npc_ranshalla;
    pNewScript->RegisterSelf();

    pNewScript = new Script;
    pNewScript->Name = "go_elune_fire";
    pNewScript->pGOUse = &GOUse_go_elune_fire;
    pNewScript->RegisterSelf();

    pNewScript = new Script;
    pNewScript->Name = "npc_artorius";
    pNewScript->GetAI = &GetAI_npc_artorius;
    pNewScript->pGossipHello = &GossipHello_npc_artorius;
    pNewScript->pGossipSelect = &GossipSelect_npc_artorius;
    pNewScript->RegisterSelf();
}
