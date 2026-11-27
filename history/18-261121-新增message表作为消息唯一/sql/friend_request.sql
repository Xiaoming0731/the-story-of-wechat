-- 好友申请表：一次申请一行，方向明确（from_id 申请 to_id）
-- 说明：uk_from_to 保证同一对用户只有一行，重复申请时业务层用
--       INSERT ... ON DUPLICATE KEY UPDATE 覆盖 apply_msg / status / created_at
CREATE TABLE IF NOT EXISTS `friend_request` (
  `id`         BIGINT       NOT NULL AUTO_INCREMENT,
  `from_id`    INT          NOT NULL COMMENT '申请人 userid',
  `to_id`      INT          NOT NULL COMMENT '被申请人 userid',
  `apply_msg`  VARCHAR(255) NOT NULL DEFAULT '' COMMENT '验证消息',
  `status`     TINYINT      NOT NULL DEFAULT 0 COMMENT '0待处理 1已同意 2已拒绝',
  `created_at` DATETIME     NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `handled_at` DATETIME     DEFAULT NULL,
  PRIMARY KEY (`id`),
  UNIQUE KEY `uk_from_to` (`from_id`,`to_id`),
  KEY `idx_to_status` (`to_id`,`status`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
