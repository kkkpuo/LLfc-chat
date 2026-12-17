const fs = require('fs');
const path = require('path');

// 教程用相对路径 'config.json'，要求启动时工作目录必须是 VarifyServer；
// 这里用 __dirname 拼绝对路径，从哪个目录启动 node 都能读到配置。
//
// config.json 含邮箱授权码，已被 .gitignore 排除、不入库；
// 仓库里放的是 config.example.json 模板。本地没有 config.json 时回退读模板并提示，
// 服务仍能启动（发邮件会因授权码为空返回 Exception(2)）。
const CONFIG_PATH = path.join(__dirname, 'config.json');
const EXAMPLE_PATH = path.join(__dirname, 'config.example.json');
let config;
if (fs.existsSync(CONFIG_PATH)) {
  config = JSON.parse(fs.readFileSync(CONFIG_PATH, 'utf8'));
} else {
  console.warn('[warn] 未找到 VarifyServer/config.json，改用 config.example.json；'
    + '请复制一份并填好 email.user / email.pass');
  config = JSON.parse(fs.readFileSync(EXAMPLE_PATH, 'utf8'));
}

const email_cfg = config.email || {};
const mysql_cfg = config.mysql || {};
const redis_cfg = config.redis || {};

const email_user = email_cfg.user || '';
const email_pass = email_cfg.pass || '';
// 163 邮箱 SMTP：smtp.163.com:465(SSL)。换成 QQ 邮箱时改成 smtp.qq.com:465 即可。
const smtp_host = email_cfg.smtp_host || 'smtp.163.com';
const smtp_port = Number(email_cfg.smtp_port || 465);

// mysql / redis 这几项本节还用不到，是后面章节（存验证码）的配置，先留好默认值
const mysql_host = mysql_cfg.host || '127.0.0.1';
const mysql_port = mysql_cfg.port || 3306;
const redis_host = redis_cfg.host || '127.0.0.1';
const redis_port = redis_cfg.port || 6379;
const redis_passwd = redis_cfg.passwd || '';

const code_prefix = 'code_';

module.exports = {
  email_pass, email_user, smtp_host, smtp_port,
  mysql_host, mysql_port,
  redis_host, redis_port, redis_passwd, code_prefix
}
