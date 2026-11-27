-- 聊天消息表：单聊一行，group_id=0；群聊 group_id 为群 id、to_id=0
CREATE TABLE IF NOT EXISTS `message` (
  `id`         BIGINT   NOT NULL AUTO_INCREMENT,
  `from_id`    INT      NOT NULL COMMENT '发送者 userid',
  `to_id`      INT      NOT NULL DEFAULT 0 COMMENT '单聊接收者，群聊填 0',
  `group_id`   INT      NOT NULL DEFAULT 0 COMMENT '群聊 id，单聊填 0',
  `type`       TINYINT  NOT NULL DEFAULT 0 COMMENT '0文本 1图片 2文件',
  `content`    TEXT     NOT NULL,
  `created_at` DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`id`),
  KEY `idx_from_to` (`from_id`,`to_id`,`id`),
  KEY `idx_to_from` (`to_id`,`from_id`,`id`),
  KEY `idx_group`   (`group_id`,`id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
