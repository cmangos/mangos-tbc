ALTER TABLE logs_db_version CHANGE COLUMN required_s2433_01_logs_anticheat required_s2497_01_logs_innodb bit;

ALTER TABLE `logs_db_version` ENGINE=InnoDB;
