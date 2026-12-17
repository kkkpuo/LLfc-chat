// 验证码之后会存进 redis（day09/day10 才用到），key 前缀统一定义在这里
let code_prefix = "code_";

// 返回给 GateServer 的业务错误码：
//   Success   验证码邮件已发出
//   RedisErr  存取 redis 失败（后续章节用）
//   Exception 发邮件/其它异常
const Errors = {
  Success: 0,
  RedisErr: 1,
  Exception: 2,
};

module.exports = { code_prefix, Errors }
