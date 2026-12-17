// ============================================================================
// day10 · redis.js —— 验证码的存取封装
//
// 为什么验证码要放 redis 而不是 JS 内存变量里：
//   1. 进程重启 / 多实例部署时内存数据会丢，redis 是独立进程，不受影响；
//   2. 需要「过期」能力 —— redis 的 EXPIRE 到点自动删 key，不用自己写定时器清理；
//   3. 后面 GateServer 也要读这个验证码（注册时校验），redis 是两边共享的存储。
//
// 对外只暴露 4 个 async 函数：GetRedis / QueryRedis / SetRedisExpire / Quit，
// 调用方 await 即可拿到结果，不用关心 ioredis 的 API。
// ============================================================================
const config_module = require('./config')
const Redis = require('ioredis')

// 创建 Redis 客户端实例（ioredis 在后台自动建连，断线会自动重连）
const RedisCli = new Redis({
  host: config_module.redis_host,       // Redis 服务器主机名
  port: config_module.redis_port,       // Redis 服务器端口号
  password: config_module.redis_passwd, // Redis 密码
})

// 监听错误信息。
// 注意：教程在 error 回调里调了 RedisCli.quit()，这里故意去掉 —— quit 会把客户端关掉，
// 之后所有命令直接 reject，且不再自动重连；只打日志、把重连交给 ioredis 更稳。
RedisCli.on('error', function (err) {
  console.log('RedisCli connect error', err.message || err)
})

/**
 * 根据 key 获取 value
 * @param {*} key
 * @returns 命中返回字符串 value；不存在 / 出错返回 null
 */
async function GetRedis(key) {
  try {
    const result = await RedisCli.get(key)
    if (result === null) {
      console.log('result:', '<' + result + '>', 'This key cannot be find...')
      return null
    }
    console.log('Result:', '<' + result + '>', 'Get key success!...')
    return result
  } catch (error) {
    console.log('GetRedis error is', error)
    return null
  }
}

/**
 * 根据 key 查询 redis 中是否存在
 * @param {*} key
 * @returns 存在返回 1；不存在 / 出错返回 null
 */
async function QueryRedis(key) {
  try {
    const result = await RedisCli.exists(key)
    // 判断该值是否为空，如果为空返回 null
    if (result === 0) {
      console.log('result:<', '<' + result + '>', 'This key is null...')
      return null
    }
    console.log('Result:', '<' + result + '>', 'With this value!...')
    return result
  } catch (error) {
    console.log('QueryRedis error is', error)
    return null
  }
}

/**
 * 设置 key 和 value，并设置过期时间（秒）
 * @param {*} key
 * @param {*} value
 * @param {*} exptime 过期秒数
 * @returns true 成功 / false 失败
 */
async function SetRedisExpire(key, value, exptime) {
  try {
    // 设置键和值
    await RedisCli.set(key, value)
    // 设置过期时间（以秒为单位）
    await RedisCli.expire(key, exptime)
    return true
  } catch (error) {
    console.log('SetRedisExpire error is', error)
    return false
  }
}

/**
 * 退出函数
 */
function Quit() {
  RedisCli.quit()
}

module.exports = { GetRedis, QueryRedis, Quit, SetRedisExpire }
