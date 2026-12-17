// 教程代码块从 GetVarifyCode 开始，省掉了文件头的 require；这里补齐。
const grpc = require('@grpc/grpc-js')
const crypto = require('crypto')
const message_proto = require('./proto')
const emailModule = require('./email')
const const_module = require('./const')
const config_module = require('./config')
const redis_module = require('./redis')   // day10：验证码存 redis，带过期时间

// 教程用 uuid 包的 uuidv4()，Node 自带 crypto.randomUUID() 生成的也是标准 v4 UUID，
// 省一个依赖；想照教程写就 npm install uuid 再 require。
function uuidv4() {
  return crypto.randomUUID()
}

// 验证码有效期（秒）。教程写 600（10 分钟），但邮件文案写的是「三分钟内完成注册」，
// 两处对不上；想让文案与有效期一致就把 600 改成 180。
const CODE_EXPIRE_SECONDS = 600

// 一个一元 RPC 的处理函数：参数固定为 (call, callback)
//   call.request  = 反序列化后的请求消息 { email }
//   callback(err, response) = 回包；err 非空表示 RPC 层失败，response 是业务结果
async function GetVarifyCode(call, callback) {
  console.log('email is ', call.request.email)
  try {
    // ① 先查 redis：key = code_ + 邮箱。
    //    命中说明这个邮箱在有效期内已经要过验证码，直接复用旧码，不重新生成
    const redis_key = const_module.code_prefix + call.request.email
    let query_res = await redis_module.GetRedis(redis_key)
    console.log('query_res is ', query_res)

    let uniqueId = query_res
    if (query_res == null) {
      // ② 未命中：生成 4 位验证码（截取 UUID 前 4 位），写入 redis 并设置过期时间
      uniqueId = uuidv4()
      if (uniqueId.length > 4) {
        uniqueId = uniqueId.substring(0, 4)
      }
      let bres = await redis_module.SetRedisExpire(redis_key, uniqueId, CODE_EXPIRE_SECONDS)
      if (!bres) {
        // 写 redis 失败（redis 没起 / 密码不对）——业务失败，回 RedisErr(1) 让 GateServer 知道
        callback(null, { email: call.request.email, error: const_module.Errors.RedisErr })
        return
      }
    }

    console.log('uniqueId is ', uniqueId)
    let text_str = '您的验证码为' + uniqueId + '请三分钟内完成注册'
    // 发送邮件（无论验证码是新的还是复用的，都重发一次，保证用户手上有最新那封）
    let mailOptions = {
      from: config_module.email_user,
      to: call.request.email,
      subject: '验证码',
      text: text_str,
    };

    let send_res = await emailModule.SendMail(mailOptions);
    console.log('send res is ', send_res)

    callback(null, { email: call.request.email, error: const_module.Errors.Success });

  } catch (error) {
    console.log('catch error is ', error.message || error)

    // 注意：语法/网络/授权码错误属于业务失败，RPC 层仍然算成功，
    // 所以第一个参数传 null，用 response.error = Exception(2) 告诉 GateServer
    callback(null, { email: call.request.email, error: const_module.Errors.Exception });
  }
}

function main() {
  const server = new grpc.Server()
  // 把 proto 里的 VarifyService 和上面的处理函数绑定起来
  server.addService(message_proto.VarifyService.service, { GetVarifyCode: GetVarifyCode })
  // 0.0.0.0:50051：监听所有网卡，GateServer 用 127.0.0.1:50051 访问
  server.bindAsync('0.0.0.0:50051', grpc.ServerCredentials.createInsecure(), (err) => {
    if (err) {
      console.error('grpc server bind failed: ', err.message)
      process.exit(1)
    }
    // @grpc/grpc-js 1.10+ 在 bindAsync 成功后自动开始监听，
    // 原来的 server.start() 已标记废弃，写了会打 deprecation 警告，这里省略。
    console.log('grpc server started on 0.0.0.0:50051')
  })
  if (!config_module.email_user || !config_module.email_pass) {
    console.warn('[warn] config.json 的 email.user / email.pass 未配置，发邮件会返回 Exception(2)')
  }
}

main()
