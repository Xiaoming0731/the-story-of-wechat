-- 群备注：每个用户对同一个群可以有自己的备注，存在群成员关系表上
-- 只影响 groupuser 中该用户自己那一行，不会影响群里其他人
ALTER TABLE `groupuser`
  ADD COLUMN `remark` VARCHAR(64) NOT NULL DEFAULT '' COMMENT '用户对该群的备注';
