const nodemailer = require('nodemailer');
const config_module = require('./config');

// transport 只建一次，内部维护到 SMTP 服务器的连接池，重复发信不用重建
let transport = nodemailer.createTransport({
  host: config_module.smtp_host,
  port: config_module.smtp_port,
  secure: config_module.smtp_port === 465,   // 465 是 SSL 直连；587/25 走 STARTTLS
  auth: {
    user: config_module.email_user,          // 发送方邮箱地址
    pass: config_module.email_pass           // 邮箱授权码（不是登录密码）
  },
  // 防止未配置/网络不通时请求一直挂着
  connectionTimeout: 8000,
  greetingTimeout: 8000,
  socketTimeout: 10000
});

/**
 * 发送邮件的函数
 * nodemailer 的 sendMail 是回调风格，这里用 Promise 包一层，
 * 外部就能 await / then-catch 地使用。
 */
function SendMail(mailOptions_) {
  return new Promise(function (resolve, reject) {
    if (!config_module.email_user || !config_module.email_pass) {
      reject(new Error('config.json 里 email.user / email.pass 未配置（pass 填邮箱授权码）'));
      return;
    }
    transport.sendMail(mailOptions_, function (error, info) {
      if (error) {
        console.log(error);
        reject(error);
      } else {
        console.log('邮件已成功发送：' + info.response);
        resolve(info.response);
      }
    });
  });
}

module.exports.SendMail = SendMail
