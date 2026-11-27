-- 离线消息投递队列：只存 message 表的 id 引用，不存消息内容
-- message 表是消息的唯一真源，这里删掉也不影响历史查询
CREATE TABLE IF NOT EXISTS `offlinemessage` (
  `userid` INT    NOT NULL COMMENT '待接收消息的 userid',
  `mid`    BIGINT NOT NULL COMMENT 'message 表的自增 id',
  KEY `idx_user_mid` (`userid`, `mid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
