ALTER TABLE db_version CHANGE COLUMN required_s2495_01_mangos_effect_misc_serverside required_s2496_01_mangos_mask_widen bit;

ALTER TABLE spell_template MODIFY EffectItemType1 bigint unsigned NOT NULL DEFAULT '0';
ALTER TABLE spell_template MODIFY EffectItemType2 bigint unsigned NOT NULL DEFAULT '0';
ALTER TABLE spell_template MODIFY EffectItemType3 bigint unsigned NOT NULL DEFAULT '0';

