const path = require('path')
const grpc = require('@grpc/grpc-js')
const protoLoader = require('@grpc/proto-loader')

// 用 proto-loader 在运行时解析 .proto，不需要像 C++ 那样先 protoc 生成代码。
// packageDefinition 是"编译后的服务/消息描述"，再交给 grpc.loadPackageDefinition
// 转成可以直接 new Server() / new Client() 的 JS 类。
const PROTO_PATH = path.join(__dirname, 'message.proto')
const packageDefinition = protoLoader.loadSync(PROTO_PATH, {
  keepCase: true,      // 保留 proto 里的字段原名（email 而不是转驼峰）
  longs: String,       // int64 用字符串表示，避免 JS number 精度丢失
  enums: String,       // 枚举用名字字符串表示
  defaults: true,      // 未设置的字段也给出默认值
  oneofs: true         // 支持 oneof
})
const protoDescriptor = grpc.loadPackageDefinition(packageDefinition)

// message.proto 里写的是 package message; 所以这里取 .message
const message_proto = protoDescriptor.message

module.exports = message_proto
