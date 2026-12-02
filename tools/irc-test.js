const tls=require('tls');
const s=tls.connect({host:'irc.libera.chat',port:6697,servername:'irc.libera.chat',rejectUnauthorized:true},()=>{
 console.log('secure',s.authorized);
 s.write('NICK meowtest'+Math.floor(1000+Math.random()*9000)+'\r\nUSER meowtest 0 * :Meow Test\r\n');
});
s.setEncoding('utf8');
s.on('data',d=>{console.log(String(d).slice(0,500)); if(String(d).includes(' 001 ')){s.write('JOIN #meowprotocol\r\n');setTimeout(()=>{s.write('QUIT :bye\r\n');},2000)}});
s.on('error',e=>{console.log('ERR',e.message);process.exit(0)});
s.on('close',()=>{console.log('CLOSE');process.exit(0)});
setTimeout(()=>process.exit(0),10000);