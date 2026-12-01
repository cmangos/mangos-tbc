ALTER TABLE db_version CHANGE COLUMN required_s2494_01_mangos_creature_immunity_flags required_s2495_01_mangos_effect_misc_serverside bit;

-- what the base points of each effect stand for (enum SpellEffectBasePointsAffect)
ALTER TABLE `spell_template` ADD COLUMN `EffectMiscServerside1` int(11) unsigned NOT NULL DEFAULT '0' AFTER `AttributesServerside`;
ALTER TABLE `spell_template` ADD COLUMN `EffectMiscServerside2` int(11) unsigned NOT NULL DEFAULT '0' AFTER `EffectMiscServerside1`;
ALTER TABLE `spell_template` ADD COLUMN `EffectMiscServerside3` int(11) unsigned NOT NULL DEFAULT '0' AFTER `EffectMiscServerside2`;

-- summons of property 121 with base points (battle standards, wards, npc totems): the base points are the health of the summon
UPDATE `spell_template` SET `EffectMiscServerside1`=1 WHERE `Id` IN(8832,11086,12506,15869,23034,23035,23538,23539,23789,24262,32194,32764,34980,38780,43302,47131); -- SpellEffectBasePointsAffect::HEALTH

