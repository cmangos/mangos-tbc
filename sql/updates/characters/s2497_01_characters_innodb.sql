ALTER TABLE character_db_version CHANGE COLUMN required_s2493_01_characters_playerbot_saved_data_drop required_s2497_01_characters_innodb bit;

ALTER TABLE `character_db_version` ENGINE=InnoDB;
ALTER TABLE `bugreport` ENGINE=InnoDB;
ALTER TABLE `character_spell_cooldown` ENGINE=InnoDB;
ALTER TABLE `event_group_chosen` ENGINE=InnoDB;
ALTER TABLE `game_event_status` ENGINE=InnoDB;
