(() => {
const main=document.querySelector('.main');
const nav=document.querySelector('#nav');

achievements.push(
 ['timely_undo','及时止喵','首次成功撤回后缀','↶'],
 ['free_observer','自由观察员','中立探索值达到100','◇'],
 ['three_routes','三路通行','中立派体验三种输入路线','≋'],
 ['hair_sacrificer','献祭者','主动献祭虚拟头发','⌁'],
 ['eternal_code','代码永恒','冯派完成1024句转换','⌘'],
 ['last_hair','最后一根','仅剩1根虚拟头发','│'],
 ['hundred_sentences','百句喵化','累计转换100句','💯'],
 ['thousand_sentences','千句成章','累计转换1000句','📚'],
 ['meow_5000','五千喵','累计生成5000个后缀','🌠'],
 ['meow_50000','喵语长河','累计生成50,000个后缀','🌌'],
 ['code_guardian','代码守门员','保护100行代码','🛡'],
 ['deep_observer','深海观察者','中立派探索值达到500','🔭'],
 ['turing_500','图灵五百','图灵派完成500次转换','🧠'],
 ['von_5000','冯派五千','冯派完成5000次转换','▦'],
 ['dual_500','双修宗师','两派各完成500次转换','∞'],
 ['faction_veteran','三派旅人','累计切换派别10次','🧭'],
 ['preset_collector','风格收藏家','保存10个风格预设','🎨'],
 ['apps_5','五路分流','配置5条应用路由','🛣'],
 ['hotkey_200','快捷键宗师','使用全局快捷键200次','⌨'],
 ['hair_sacrifice_100','百根献祭','主动献祭100根头发','⌁'],
 ['hair_debt','发际线负翁','把头发献祭到负数','📉']);

const achievementScopes={
 'turing_forever':'turing','turing_500':'turing',
 'plaid_heir':'von','eternal_code':'von','von_5000':'von',
 'absolute_neutral':'neutral','deep_observer':'neutral','free_observer':'neutral','three_routes':'neutral',
 'hair_warning':'von','no_hair':'von','last_hair':'von','hair_sacrificer':'von','hair_sacrifice_100':'von','hair_debt':'von'
};
function scopeMatches(id,faction){const scope=achievementScopes[id];return !scope||scope==='all'||scope===faction}
function definitionsFor(faction){return achievements.filter(a=>scopeMatches(a[0],faction))}
function unlockedFor(faction){return new Set((state.factionAchievements&&state.factionAchievements[faction])||(faction===state.faction?(state.achievements||[]):[]))}
function timesFor(faction){return (state.factionAchievementTimes&&state.factionAchievementTimes[faction])||(faction===state.faction?(state.achievementTimes||{}):{})}
function factionLabel(id){return id==='von'?'冯·诺依曼派':id==='neutral'?'中立派':'图灵派'}
function modeLabel(){return state.inputMode==='off'?'已关闭':state.inputMode==='basic'?'基础模式':'内置输入法'}

const icons={
 home:'M3 10.2 12 3l9 7.2V21H3Z M9 21v-7h6v7',
 convert:'m13 2-9 12h7l-1 8 10-13h-7Z',
 profile:'M8 4h8v4a4 4 0 0 1-8 0ZM7 21h10M12 15v6',
 cipher:'M6 10V8a6 6 0 0 1 12 0v2M5 10h14v11H5Zm7 4v3',
 chat:'M4 5h16v11H9l-5 4Z M8 9h8M8 12h5',
 settings:'M12 15a3 3 0 1 0 0-6 3 3 0 0 0 0 6ZM19.4 15a1.7 1.7 0 0 0 .3 1.9l.1.1-2.8 2.8-.1-.1a1.7 1.7 0 0 0-1.9-.3 1.7 1.7 0 0 0-1 1.6v.2h-4v-.2a1.7 1.7 0 0 0-1-1.6 1.7 1.7 0 0 0-1.9.3l-.1.1L4.2 17l.1-.1a1.7 1.7 0 0 0 .3-1.9 1.7 1.7 0 0 0-1.6-1H2.8v-4H3a1.7 1.7 0 0 0 1.6-1 1.7 1.7 0 0 0-.3-1.9L4.2 7 7 4.2l.1.1a1.7 1.7 0 0 0 1.9.3 1.7 1.7 0 0 0 1-1.6v-.2h4V3a1.7 1.7 0 0 0 1 1.6 1.7 1.7 0 0 0 1.9-.3l.1-.1L19.8 7l-.1.1a1.7 1.7 0 0 0-.3 1.9 1.7 1.7 0 0 0 1.6 1h.2v4H21a1.7 1.7 0 0 0-1.6 1Z'
};
for(const button of nav.querySelectorAll('button')){
 const ico=button.querySelector('.ico');
 const path=icons[button.dataset.icon];
 if(ico&&path)ico.innerHTML='<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="'+path+'"/></svg>';
}

function navigate(page,replace=false){
 if(!document.getElementById('page-'+page))page='home';
 const hash='#/'+page;
 if(location.hash!==hash)history[replace?'replaceState':'pushState']({page},'',hash);
 show(page);
}
function show(page){
 document.querySelectorAll('.page').forEach(el=>el.classList.toggle('active',el.id==='page-'+page));
 document.querySelectorAll('#nav button').forEach(el=>el.classList.toggle('active',el.dataset.page===page));
 main.scrollTop=0;
}
go=page=>navigate(page);more=page=>navigate(page);

function makePage(id,className=''){
 const section=document.createElement('section');
 section.id='page-'+id;section.className=('page '+className).trim();
 main.appendChild(section);return section;
}
function backButton(){
 const b=document.createElement('button');b.className='btn route-back';b.textContent='← 返回';b.onclick=()=>history.back();return b;
}
const appsPage=makePage('app-routes');
appsPage.innerHTML='<h2>应用规则</h2><p class="muted">关闭的应用始终保留原文。基础模式只处理兼容文本框；内置输入法模式处理所有允许的应用。</p>'+
 '<div class="card"><div class="grid two"><label>程序文件名<input class="input" id="app-exe" placeholder="例如 weixin.exe"></label>'+
 '<label>处理路线<select class="input" id="app-route"><option value="auto">自动</option><option value="basic">基础模式</option><option value="ime">内置输入法</option><option value="disabled">完全禁用</option></select></label></div>'+
 '<div class="actions" style="margin-top:12px"><button class="btn primary" id="app-save">保存规则</button></div></div><div id="app-list" class="grid" style="margin-top:14px"></div>';
appsPage.prepend(backButton());
document.querySelector('#app-save').onclick=()=>send('input.apps.set',{exe:document.querySelector('#app-exe').value,route:document.querySelector('#app-route').value});
const historyPage=makePage('history');
historyPage.innerHTML='<div class="page-head"><div><h2>最近修改</h2><p>用于恢复在其他应用中用错输入模式的文本，不是快速转换历史。按当前用户加密保存，最多 20 条或 24 小时。</p></div><button class="btn danger" id="history-clear">清空记录</button></div><div class="diagnostic">回到目标应用后按 Ctrl + Alt + F8 撤回最近一次基础模式转换。</div><div id="history-records" class="grid" style="margin-top:14px"></div><div id="history-reveal" class="diagnostic" hidden></div>';
historyPage.prepend(backButton());
document.querySelector('#history-clear').onclick=()=>send('replacement.clear');
const stylesSource=document.querySelector('#more-styles');
const styleModal=document.createElement('div');styleModal.className='modal-layer';styleModal.hidden=true;
styleModal.innerHTML='<div class="modal-card"><div class="modal-head"><b>语言风格</b><button class="modal-close" aria-label="关闭">×</button></div><div id="style-modal-body"></div></div>';
document.body.appendChild(styleModal);
if(stylesSource){
 const close=stylesSource.querySelector('[data-more-close]');if(close)close.remove();
 const head=stylesSource.querySelector('.page-head');if(head)head.remove();
 stylesSource.className='';styleModal.querySelector('#style-modal-body').appendChild(stylesSource);
}
const cadenceField=document.createElement('div');cadenceField.innerHTML='<label for="style-cadence">标点添加方式</label><select class="input" id="style-cadence"><option value="normal">正常 · 完整句标点前</option><option value="more">更多 · 每个标点前</option><option value="random">随机 · 随机标点前</option></select>';
document.querySelector('#style-repeat-mode')?.parentElement.after(cadenceField);
const previousStyleForm=styleForm;
const positionField=document.querySelector('#style-position');if(positionField){positionField.value='before';positionField.parentElement.style.display='none'}
styleForm=()=>({...previousStyleForm(),cadence:document.querySelector('#style-cadence')?.value||'normal'});
const originalSchedulePreview=schedulePreview;
schedulePreview=()=>{originalSchedulePreview();const mode=document.querySelector('#style-cadence')?.value||'normal';const suffix=document.querySelector('#style-suffix')?.value||'喵';const sample=mode==='more'?'你好'+suffix+'，今天顺利吗'+suffix+'？':mode==='random'?'你好，今天顺利吗？（随机选取标点）':'你好，今天顺利吗'+suffix+'？';document.querySelector('#style-preview').textContent=sample};
document.querySelector('#style-cadence').onchange=()=>schedulePreview();
function openStyleModal(){styleModal.hidden=false}
function closeStyleModal(){styleModal.hidden=true}
styleModal.querySelector('.modal-close').onclick=closeStyleModal;
styleModal.addEventListener('click',e=>{if(e.target===styleModal)closeStyleModal()});
document.addEventListener('keydown',e=>{if(e.key==='Escape'&&!styleModal.hidden)closeStyleModal()});
const cipherPage=document.querySelector('#more-cipher');
cipherPage.id='page-cipher';cipherPage.className='page cipher-page';main.appendChild(cipherPage);
const cipherBack=cipherPage.querySelector('[data-more-close]');if(cipherBack)cipherBack.remove();
const cipherHead=cipherPage.querySelector('.page-head');
if(cipherHead){
 cipherHead.querySelector('h3').textContent='喵语密电';
 cipherHead.querySelector('p').textContent='先选类型，再生成或解开；社区公开任何人可解码，私人密电需要密码。';
}
cipherPage.querySelectorAll('#cipher-community,#cipher-private').forEach(el=>el.remove());
const oldCipherTabs=cipherPage.querySelector('.actions');if(oldCipherTabs)oldCipherTabs.remove();
const cipherKinds=document.createElement('div');cipherKinds.className='cipher-kinds';
cipherKinds.innerHTML='<button class="chip active" data-cipher-kind="community">社区公开</button><button class="chip" data-cipher-kind="private">私人密电</button>';
cipherPage.querySelector('.converter').before(cipherKinds);

const passwordFields=document.createElement('div');passwordFields.className='grid two';passwordFields.style.margin='12px 0';
passwordFields.innerHTML='<label>密码<input type="password" class="input" id="private-password" autocomplete="off" placeholder="8–64字符"></label><label>确认密码（仅生成时）<input type="password" class="input" id="private-confirm" autocomplete="off"></label><label><input type="checkbox" id="private-show">显示密码</label>';
cipherKinds.after(passwordFields);passwordFields.hidden=true;
document.getElementById('private-show').onchange=e=>passwordFields.querySelectorAll('input:not([type=checkbox])').forEach(el=>el.type=e.target.checked?'text':'password');

let cipherMode='community';
function selectCipher(mode){
 cipherMode=mode;
 passwordFields.hidden=mode!=='private';
 if(mode!=='private')passwordFields.querySelectorAll('input:not([type=checkbox])').forEach(el=>el.value='');
 cipherKinds.querySelectorAll('[data-cipher-kind]').forEach(b=>b.classList.toggle('active',b.dataset.cipherKind===mode));
 document.querySelector('#cipher-count').textContent=document.querySelector('#cipher-input').value.length+' / '+(mode==='community'?'200':'4096');
 document.querySelector('#cipher-output').value='';
}
cipherKinds.querySelectorAll('[data-cipher-kind]').forEach(b=>b.onclick=()=>selectCipher(b.dataset.cipherKind));
selectCipher('community');
document.querySelector('#cipher-input').oninput=e=>document.querySelector('#cipher-count').textContent=e.target.value.length+' / '+(cipherMode==='community'?'200':'4096');
function cipherAction(encrypt){
 const text=document.querySelector('#cipher-input').value;
 if(cipherMode==='community'&&!state.communityAccepted){toast('请先确认社区公约');return;}
 if(cipherMode==='private')send(encrypt?'cipher.private.encrypt':'cipher.private.decrypt',{text,password:document.getElementById('private-password').value,confirmation:document.getElementById('private-confirm').value});
 else send(encrypt?'cipher.community.encrypt':'cipher.community.decrypt',{text});
}
document.querySelector('#cipher-encrypt').onclick=()=>cipherAction(true);
document.querySelector('#cipher-decrypt').onclick=()=>cipherAction(false);
document.querySelector('#cipher-copy').onclick=()=>send('clipboard.set',{text:document.querySelector('#cipher-output').value});
document.querySelector('#accept-community').onclick=e=>{e.preventDefault();send('community.accept')};
const communityNotice=document.querySelector('#community-notice');

const chatPage=makePage('chat');
chatPage.innerHTML='<div class="page-head"><div><h2>喵语聊天室</h2><p>默认 UTF-8；默认加入 <code>#meowprotocol</code>。输入喵/咪/· 自动识别摩斯码，字母直读只收 A-Z 和标点。</p></div><div class="actions"><span id="chat-status" class="tag">本地</span><button class="btn" id="chat-tech">日志</button><button class="btn" id="irc-login">登录</button><button class="btn" id="morse-help">摩斯说明</button><button class="btn" id="open-libera">打开网页</button></div></div><div class="chat-layout chat-single"><div class="card chat-panel"><div class="chat-connect"><label>昵称<input class="input" id="irc-nick" maxlength="24"></label><label>频道<input class="input" id="irc-channel" value="#meowprotocol"></label><button class="btn" id="irc-connect">连接 Libera</button></div><div id="sasl-banner" class="sasl-banner" hidden><b>需要登录 IRC 账号</b><p>当前网络要求完成 SASL 身份认证后才能进入社区。请使用已完成邮箱验证的 Libera.Chat 账号登录。</p><div class="actions"><button class="btn primary" id="sasl-login">登录</button><button class="btn" id="sasl-guide">注册指南</button></div></div><div id="chat-messages" class="chat-messages"></div><div class="chat-composer"><textarea id="chat-input" class="input" placeholder="输入文字，Enter 发送；Shift+Enter 换行"></textarea><div id="chat-preview" class="diagnostic">编码预览会显示在这里</div><div class="chat-suggestions" id="chat-suggestions"></div><div class="actions"><button class="btn primary" id="chat-send">发送</button><button class="btn" id="chat-ask">提示回复</button><label class="chat-toggle"><input id="chat-show-plain" type="checkbox" checked>显示译文</label><label class="chat-toggle"><input id="morse-direct" type="checkbox">字母直读</label></div><div id="morse-direct-echo" class="diagnostic" hidden></div></div></div></div><div class="modal-layer" id="irc-login-modal" hidden><div class="modal-card" style="max-width:520px"><div class="modal-head"><b>SASL 登录（可选）</b><button class="modal-close" id="irc-login-close">×</button></div><p class="settings-note">Libera 的部分网络要求 SASL 登录。账号密码只用于本次连接，不写入配置文件。游客可留空。</p><label>账号<input class="input" id="irc-account" maxlength="64" autocomplete="username"></label><label>密码<input type="password" class="input" id="irc-password" maxlength="256" autocomplete="current-password"></label><label class="chat-toggle" style="margin-top:10px"><input id="irc-remember" type="checkbox">记住账号（不保存密码）</label><div class="actions" style="margin-top:12px"><button class="btn primary" id="irc-login-connect">登录并连接</button><button class="btn" id="irc-login-cancel">取消</button></div></div></div><div class="modal-layer" id="chat-tech-modal" hidden><div class="modal-card"><div class="modal-head"><b>IRC 技术日志</b><button class="modal-close" id="chat-tech-close">×</button></div><p class="settings-note">默认折叠服务器原始 NOTICE/ERROR；只用于排查连接问题，不含密码。</p><pre id="chat-tech-log" class="tech-log"></pre></div></div><div class="modal-layer" id="morse-modal" hidden><div class="modal-card"><div class="modal-head"><b>摩斯说明与键盘</b><button class="modal-close" id="morse-close">×</button></div><p class="settings-note">默认 UTF-8；纯喵/咪/· 输入自动识别摩斯码。开启字母直读后，键盘 A-Z 和常用标点会直接转成喵/咪码，拼音按字母发送；不经过中文候选。Libera 使用游客昵称，不保存密码，昵称冲突会自动改号。</p><div id="morse-keyboard" class="morse-keyboard"></div></div></div>';

const chatMessages=[];
const chatTechLog=[];
let directMorse=false,directLetters=[];
const chatSymbols=['喵','咪','呜','嗷'];
const morseMap={A:'喵咪',B:'咪喵喵喵',C:'咪喵咪喵',D:'咪喵喵',E:'喵',F:'喵喵咪喵',G:'咪咪喵',H:'喵喵喵喵',I:'喵喵',J:'喵咪咪咪',K:'咪喵咪',L:'喵咪喵喵',M:'咪咪',N:'咪喵',O:'咪咪咪',P:'喵咪咪喵',Q:'咪咪喵咪',R:'喵咪喵',S:'喵喵喵',T:'咪',U:'喵喵咪',V:'喵喵喵咪',W:'喵咪咪',X:'咪喵喵咪',Y:'咪喵咪咪',Z:'咪咪喵喵','0':'咪咪咪咪咪','1':'喵咪咪咪咪','2':'喵喵咪咪咪','3':'喵喵喵咪咪','4':'喵喵喵喵咪','5':'喵喵喵喵喵','6':'咪喵喵喵喵','7':'咪咪喵喵喵','8':'咪咪咪喵喵','9':'咪咪咪咪喵','.':'喵咪喵咪喵咪',',':'咪咪喵喵咪咪','?':'喵喵咪咪喵喵','!':'咪喵咪喵咪咪','/':'咪喵喵咪喵','-':'咪喵喵喵喵咪',':':'咪咪咪喵喵喵',';':'咪喵咪喵咪喵','(':'咪喵咪咪喵',')':'咪喵咪咪喵咪','@':'喵咪咪喵咪喵',"'":'喵咪咪咪咪喵','"':'喵咪喵喵咪喵'};
const morseOrder=['Q','W','E','R','T','Y','U','I','O','P','A','S','D','F','G','H','J','K','L','Z','X','C','V','B','N','M','0','1','2','3','4','5','6','7','8','9','.',',','?','!','/','-',':',';','(',')','@'];
const morseReverse=Object.fromEntries(Object.entries(morseMap).map(([k,v])=>[v,k]));
function bytesOf(text){return new TextEncoder().encode(text)}
function utf8ChatEncode(text){let out='',count=0;for(const b of bytesOf(text)){for(const shift of [6,4,2,0]){if(count&&count%64===0)out+='。';else if(count&&count%16===0)out+='，';out+=chatSymbols[(b>>shift)&3];count++}}return out}
function utf8ChatDecode(encoded){const values=[];for(const c of encoded){const i=chatSymbols.indexOf(c);if(i>=0)values.push(i)}if(values.length%4)return '';const bytes=new Uint8Array(values.length/4);for(let i=0;i<values.length;i+=4)bytes[i/4]=(values[i]<<6)|(values[i+1]<<4)|(values[i+2]<<2)|values[i+3];try{return new TextDecoder('utf-8',{fatal:true}).decode(bytes)}catch{return ''}}
function normalizeMorse(text){return text.replace(/^\s*\[MORSE\]\s*/i,'').replace(/[^喵咪·\s]/g,'').replace(/\s+/g,' ').trim()}
function morseToText(code){
 const parts=code.replace(/\//g,' / ').split(/[·\s]+/).filter(Boolean);let out='';
 for(const part of parts){if(part==='/'){out+=' ';continue}out+=morseReverse[part]||'?'}
 return out.trim();
}
function detectChatPayload(text){
 const trimmed=text.trim();
 if(/^\s*\[MORSE\]/i.test(trimmed)||/^[喵咪·\s]+$/.test(trimmed)){const encoded=normalizeMorse(trimmed);return {mode:'morse',encoded,plain:morseToText(encoded)||'（摩斯码无法解出）'}}
 return {mode:'utf8',encoded:utf8ChatEncode(trimmed),plain:trimmed};
}
function chatTag(mode){return mode==='morse'?'MORSE':mode==='text'?'TEXT':'UTF8'}
function addChat(mode,encoded,plain,nick,self){chatMessages.push({mode,encoded,plain,nick,self,time:Date.now()});renderChat()}
function addSystem(text){chatMessages.push({mode:'text',encoded:'',plain:text,nick:'系统',self:false,time:Date.now()});renderChat()}
function pushTechLog(text){const line=String(text||'').trim();if(!line||chatTechLog.includes(line))return;chatTechLog.push(line);if(chatTechLog.length>80)chatTechLog.shift();const pre=document.querySelector('#chat-tech-log');if(pre)pre.textContent=chatTechLog.join('\n')}
function renderChat(){
 const box=document.querySelector('#chat-messages');if(!box)return;box.replaceChildren();
 if(!chatMessages.length)box.innerHTML='<div class="diagnostic">聊天室已就绪。连接 Libera 或先发一条本地消息。</div>';
 for(const msg of chatMessages){
  const row=document.createElement('div');row.className='chat-msg '+(msg.mode==='morse'?'morse':'utf8')+(msg.self?' self':'');
  const meta=document.createElement('div');meta.className='chat-meta';
  const tag=document.createElement('span');tag.className='tag';tag.textContent='['+chatTag(msg.mode)+'] '+msg.nick+' · '+new Date(msg.time).toLocaleTimeString('zh-CN',{hour:'2-digit',minute:'2-digit'});
  const speak=document.createElement('button');speak.className='chat-mini';speak.title='朗读这条喵语';speak.textContent='🔊';speak.onclick=()=>send('speak.text',{text:msg.encoded});
  meta.append(tag,speak);row.appendChild(meta);
  const encoded=document.createElement('div');encoded.className='chat-encoded';encoded.textContent=msg.encoded;row.appendChild(encoded);
  const plain=document.createElement('div');plain.className='chat-plain';plain.textContent=msg.plain;plain.hidden=!document.querySelector('#chat-show-plain')?.checked;row.appendChild(plain);
  box.appendChild(row);
 }
 box.scrollTop=box.scrollHeight;
}
function directCode(){return directLetters.map(ch=>ch===' '?'/':morseMap[ch]||'').filter(Boolean).join('·')}
function updateChatPreview(){
 const preview=document.querySelector('#chat-preview');
 if(directMorse){const code=directCode();preview.textContent=code?'[MORSE] '+(code.length>160?code.slice(0,160)+'…':code):'字母直读：等待输入…';return}
 const text=document.querySelector('#chat-input').value;
 if(!text){preview.textContent='编码预览会显示在这里';return}
 const payload=detectChatPayload(text);
 preview.textContent='['+chatTag(payload.mode)+'] '+(payload.encoded.length>160?payload.encoded.slice(0,160)+'…':payload.encoded);
}
function updateDirectEcho(){
 const echo=document.querySelector('#morse-direct-echo');if(!echo)return;
 if(!directMorse||!directLetters.length){echo.hidden=true;echo.textContent='';return}
 echo.hidden=false;echo.textContent=directLetters.map(ch=>ch===' '?'/':ch+' '+morseMap[ch]).join('  ');
}
let ircReady=false,ircConnecting=false,ircNick='',ircChannel='#meowprotocol',ircAccount='',ircPassword='';try{ircAccount=localStorage.getItem('meow-irc-account')||''}catch{}
const randomNick=()=>'meow-'+Math.floor(1000+Math.random()*9000);
function setIrcStatus(text,connected){const el=document.querySelector('#chat-status');if(el){el.textContent=text;el.classList.toggle('tag-good',!!connected)}}
function connectIrc(){
 if(ircConnecting||ircReady){send('irc.disconnect');ircConnecting=false;ircReady=false;document.querySelector('#irc-connect').textContent='连接 Libera';setIrcStatus('本地',false);return}
 const nick=document.querySelector('#irc-nick').value.trim()||randomNick();
 const channel=document.querySelector('#irc-channel').value.trim()||'#meowprotocol';
 ircNick=nick.replace(/[^A-Za-z0-9_\-\[\]\\`^{}]/g,'').slice(0,20)||randomNick();
 ircChannel=channel.startsWith('#')?channel:'#'+channel;
 ircConnecting=true;document.querySelector('#irc-connect').textContent='取消连接';setIrcStatus('连接中…',false);
 send('irc.connect',{nickname:ircNick,channel:ircChannel,account:ircPassword?ircAccount:'',password:ircPassword});
}
function handleIrcEvent(m){
 if(m.type==='irc.status'){
  const status=m.status||'';
  if(status==='connecting'){ircConnecting=true;setIrcStatus(m.detail||'连接中…',false);const banner=document.querySelector('#sasl-banner');if(banner)banner.hidden=true}
  else if(status==='tls'){setIrcStatus(m.detail||'TLS 已连接',false)}
  else if(status==='connected'){ircConnecting=false;setIrcStatus(m.detail||'已连接',true);document.querySelector('#irc-connect').textContent='断开 Libera'}
  else if(status==='joined'){ircConnecting=false;ircReady=true;setIrcStatus(m.detail||('已加入 '+ircChannel),true);document.querySelector('#irc-connect').textContent='断开 Libera';const banner=document.querySelector('#sasl-banner');if(banner)banner.hidden=true}
  else if(status==='error'){
   ircConnecting=false;ircReady=false;setIrcStatus('认证/连接失败',false);document.querySelector('#irc-connect').textContent='连接 Libera';
   const detail=m.detail||'未知错误';pushTechLog(detail);
   if(/SASL 认证失败|authentication failed/i.test(detail)){addSystem('SASL 登录失败，请检查账号和密码。');toast('SASL 登录失败，请检查账号和密码');setTimeout(()=>openLogin(),300)}
   else if(/sasl|authentication/i.test(detail)){addSystem('当前网络要求 SASL 认证。请登录自己的 Libera.Chat 账号后再加入社区。');const banner=document.querySelector('#sasl-banner');if(banner)banner.hidden=false;toast('当前网络要求 SASL，请登录');setTimeout(()=>openLogin(),350)}
   else addSystem('连接失败：'+(detail||'未知错误'));
  }
  else if(status==='disconnected'){ircConnecting=false;ircReady=false;setIrcStatus('已断开',false);document.querySelector('#irc-connect').textContent='连接 Libera'}
  return;
 }
 if(m.type==='irc.message'){
  const body=m.text||'';const tagged=body.match(/^\[(UTF8|MORSE)\]\s*([\s\S]*)$/i);
  if(tagged){const mode=tagged[1].toLowerCase()==='morse'?'morse':'utf8';const encoded=tagged[2];addChat(mode,encoded,mode==='morse'?morseToText(encoded):utf8ChatDecode(encoded),m.nickname||'?',m.nickname===ircNick)}
  else addChat('text',body,body,m.nickname||'?',m.nickname===ircNick);
  return;
 }
 if(m.type==='irc.users'){if(ircReady)setIrcStatus('已加入 '+ircChannel+' · '+m.count+' 人',true);return}
 if(m.type==='irc.notice'){pushTechLog(m.text||'');return}
}
function sendDirect(){
 const typed=document.querySelector('#chat-input').value.replace(/[^A-Za-z.,?!'/:;()@\- ]/g,'').toUpperCase();
 if(!directLetters.length&&typed)directLetters=typed.split('');
 if(!directLetters.length){toast('先按 A-Z 或标点');return}
 const encoded=directCode(),plain=directLetters.join('');
 addChat('morse',encoded,plain,ircNick||'我',true);
 if(ircReady)send('irc.send',{channel:ircChannel,text:'[MORSE] '+encoded});
 directLetters=[];document.querySelector('#chat-input').value='';updateDirectEcho();updateChatPreview();
}
function sendChat(){
 if(directMorse){sendDirect();return}
 const input=document.querySelector('#chat-input');const text=input.value.trim();if(!text){toast('先输入要发送的文字');return}
 const payload=detectChatPayload(text);addChat(payload.mode,payload.encoded,payload.plain,ircNick||'我',true);
 if(ircReady)send('irc.send',{channel:ircChannel,text:'['+chatTag(payload.mode)+'] '+payload.encoded});
 input.value='';document.querySelector('#chat-suggestions').replaceChildren();updateChatPreview();
}
async function askReply(){
 const cfg=loadApiConfig();if(!cfg||!cfg.endpoint){toast('请先在设置 → API 与提示中保存接口');return}
 const context=chatMessages.slice(-8).map(m=>m.nick+': '+m.plain).join('\n');const draft=document.querySelector('#chat-input').value.trim();
 const prompt='Suggest 3 short friendly chat replies. Return one per line, no numbering. Context:\n'+context+'\nDraft: '+draft;
 toast('正在请求回复提示…');
 try{
  const out=await apiChat(cfg,[{role:'system',content:'You suggest short chat replies. Return only the suggestions, one per line.'},{role:'user',content:prompt}],0.3);
  const box=document.querySelector('#chat-suggestions');box.replaceChildren();
  String(out).split(/\r?\n/).map(s=>s.replace(/^[\d\-\*\s.、]+/,'').trim()).filter(Boolean).slice(0,3).forEach(s=>{const b=document.createElement('button');b.className='chip';b.textContent=s;b.onclick=()=>{document.querySelector('#chat-input').value=s;updateChatPreview()};box.appendChild(b)});
  toast('已生成回复建议');
 }catch(error){toast('提示失败：'+(error?.message||'网络或跨域限制'))}
}
document.querySelector('#chat-input').value='';document.querySelector('#irc-nick').value=randomNick();
document.querySelector('#chat-input').oninput=e=>{
 if(directMorse){
  const clean=e.target.value.replace(/[^A-Za-z.,?!'/:;()@\- ]/g,'').toUpperCase();
  e.target.value=clean;directLetters=clean.split('');updateDirectEcho();updateChatPreview();return;
 }
 updateChatPreview();
};
document.querySelector('#chat-input').onkeydown=e=>{if(!directMorse&&e.key==='Enter'&&!e.shiftKey){e.preventDefault();sendChat()}};
document.addEventListener('keydown',e=>{
 if(!directMorse||!document.querySelector('#page-chat').classList.contains('active'))return;
 if(e.ctrlKey||e.metaKey||e.altKey)return;
 if(e.key==='Enter'){e.preventDefault();sendDirect();return}
 if(e.key==='Backspace'){e.preventDefault();directLetters.pop();updateDirectEcho();updateChatPreview();return}
 if(e.key==='Escape'){e.preventDefault();const box=document.querySelector('#morse-direct');box.checked=false;box.onchange({target:{checked:false}});return}
 if(e.key===' '){e.preventDefault();directLetters.push(' ');updateDirectEcho();updateChatPreview();return}
 if(/^[A-Za-z]$/.test(e.key)){e.preventDefault();directLetters.push(e.key.toUpperCase());updateDirectEcho();updateChatPreview();return}
 if(".,?!'/ :;()@-".includes(e.key)){e.preventDefault();directLetters.push(e.key);updateDirectEcho();updateChatPreview();return}
 e.preventDefault();
});
document.querySelector('#morse-direct').onchange=e=>{
 directMorse=!!e.target.checked;directLetters=[];
 const input=document.querySelector('#chat-input');
 input.value='';input.inputMode=directMorse?'latin':'text';
 input.placeholder=directMorse?'字母直读：按 A-Z / 标点，Enter 发送':'输入文字，Enter 发送；Shift+Enter 换行';
 if(directMorse)input.focus();
 updateDirectEcho();updateChatPreview();
};
document.querySelector('#chat-send').onclick=sendChat;
document.querySelector('#irc-connect').onclick=connectIrc;
const loginModal=document.querySelector('#irc-login-modal');
function openLogin(){
 document.querySelector('#irc-account').value=ircAccount;
 document.querySelector('#irc-password').value='';
 const remember=document.querySelector('#irc-remember');if(remember)remember.checked=!!ircAccount;
 loginModal.hidden=false;
}
document.querySelector('#irc-login').onclick=openLogin;
document.querySelector('#sasl-login').onclick=openLogin;
document.querySelector('#sasl-guide').onclick=()=>send('open.url',{url:'https://libera.chat/guides/sasl'});
document.querySelector('#irc-login-close').onclick=()=>{loginModal.hidden=true};
document.querySelector('#irc-login-cancel').onclick=()=>{loginModal.hidden=true};
document.querySelector('#irc-login-connect').onclick=()=>{
 ircAccount=document.querySelector('#irc-account').value.trim();
 ircPassword=document.querySelector('#irc-password').value;
 try{if(document.querySelector('#irc-remember').checked)localStorage.setItem('meow-irc-account',ircAccount);else localStorage.removeItem('meow-irc-account')}catch{}
 loginModal.hidden=true;
 if(ircConnecting||ircReady){send('irc.disconnect');ircConnecting=false;ircReady=false;setTimeout(connectIrc,350)}else connectIrc();
};
const techModal=document.querySelector('#chat-tech-modal');
document.querySelector('#chat-tech').onclick=()=>{const pre=document.querySelector('#chat-tech-log');pre.textContent=chatTechLog.length?chatTechLog.join('\n'):'暂无技术日志';techModal.hidden=false};
document.querySelector('#chat-tech-close').onclick=()=>{techModal.hidden=true};
techModal.onclick=e=>{if(e.target===techModal)techModal.hidden=true};
document.querySelector('#open-libera').onclick=()=>send('open.url',{url:'https://web.libera.chat/#'+(ircChannel||'#meowprotocol').replace(/^#/,'')});
const morseModal=document.querySelector('#morse-modal');
document.querySelector('#morse-help').onclick=()=>{morseModal.hidden=false};
document.querySelector('#morse-close').onclick=()=>{morseModal.hidden=true};
morseModal.onclick=e=>{if(e.target===morseModal)morseModal.hidden=true};
document.querySelector('#chat-ask').onclick=askReply;
document.querySelector('#chat-show-plain').onchange=()=>{document.querySelectorAll('.chat-plain').forEach(el=>{el.hidden=!document.querySelector('#chat-show-plain').checked})};
const keyboard=document.querySelector('#morse-keyboard');
for(const key of morseOrder){const b=document.createElement('button');b.className='morse-key';b.innerHTML='<b>'+key+'</b><small>'+morseMap[key]+'</small>';b.title=key+' = '+morseMap[key];b.onclick=()=>{const input=document.querySelector('#chat-input');input.value+=(input.value&&!input.value.endsWith('·')?'·':'')+morseMap[key]+'·';updateChatPreview();input.focus()};keyboard.appendChild(b)}
const spaceKey=document.createElement('button');spaceKey.className='morse-key';spaceKey.innerHTML='<b>空格</b><small>/</small>';spaceKey.onclick=()=>{const input=document.querySelector('#chat-input');input.value+=' / ';updateChatPreview();input.focus()};keyboard.appendChild(spaceKey);
renderChat();const settings=document.querySelector('#page-settings');
const grid=settings.querySelector('.grid');
const oldCards=[...grid.children];
const profileCard=oldCards.find(c=>c.querySelector('#profile-nickname'));
const factionCard=oldCards.find(c=>c.querySelector('[data-faction]'));
const behaviorCard=oldCards.find(c=>c.querySelector('#setting-tray'));
const shortcutCard=oldCards.find(c=>c.querySelector('code'));
grid.className='settings-wrap';grid.replaceChildren();

function group(id,icon,title,desc,open=false){
 const details=document.createElement('details');details.className='settings-group';details.id=id;details.open=open;
 details.innerHTML='<summary><span class="sg-ico">'+icon+'</span><span class="sg-text"><b>'+title+'</b><small>'+desc+'</small></span><span class="sg-arrow">⌄</span></summary><div class="sg-body"></div>';
 grid.appendChild(details);return details;
}

const profileGroup=group('settings-profile','喵','个人资料与主题','昵称、派别与界面主题',true);
if(profileCard)profileGroup.querySelector('.sg-body').appendChild(profileCard);
if(factionCard){factionCard.classList.add('settings-factions');profileGroup.querySelector('.sg-body').appendChild(factionCard);}
const transferCard=document.createElement('div');transferCard.className='card flat';
transferCard.innerHTML='<h3>个人数据备份</h3><p class="settings-note">完整档案使用密码加密，导入时必须填写导出时的昵称和密码。个人分享海报从首页生成，海报不包含完整档案。</p><div class="grid two"><label>档案昵称<input class="input" id="transfer-nickname" maxlength="32" autocomplete="off"></label><label>导出 / 导入密码<input class="input" id="transfer-password" type="password" maxlength="64" autocomplete="off" placeholder="至少 8 个字符"></label></div><div class="actions" style="margin-top:12px"><button class="btn primary" id="profile-export">导出加密档案</button><button class="btn" id="profile-import">导入加密档案</button></div>';
profileGroup.querySelector('.sg-body').appendChild(transferCard);
const shareModal=document.createElement('div');shareModal.className='modal-layer';shareModal.id='share-modal';shareModal.hidden=true;
shareModal.innerHTML='<div class="modal-card share-card"><div class="modal-head"><b>个人分享海报</b><button class="modal-close" id="share-close">×</button></div><div id="share-visual"><div class="share-kicker">MEOW PROTOCOL · 个人档案</div><h3 id="share-name"></h3><p id="share-faction"></p><div class="share-growth" id="share-growth"></div><div class="share-badges" id="share-badges"></div><div class="share-qr" id="share-qr"></div><small id="share-signature"></small><small><span id="share-qr-hint"></span></small></div><div class="actions" style="margin-top:12px"><button class="btn primary" id="share-save">保存海报照片</button><button class="btn" id="share-copy">复制档案文字</button></div></div>';
document.body.appendChild(shareModal);
let shareData='',shareSvg='',shareHtmlSvg='',shareUrl='',shareHtmlMode=false;
const saveHtmlButton=document.createElement('button');saveHtmlButton.className='btn';saveHtmlButton.textContent='保存离线页面';
document.querySelector('#share-copy').after(saveHtmlButton);
const switchQrButton=document.createElement('button');switchQrButton.className='btn';switchQrButton.textContent='HTML 二维码（部分扫码器不支持）';
saveHtmlButton.after(switchQrButton);
function renderShareQr(){
 const box=document.querySelector('#share-qr');
 box.innerHTML=shareHtmlMode?shareHtmlSvg:shareSvg;
 switchQrButton.textContent=shareHtmlMode?'切换为文字码':'切换为离线页面码';
 document.querySelector('#share-qr-hint').textContent=shareHtmlMode?'离线档案页 · 扫码器需支持打开 data 链接，也可保存 HTML 页面':'文字码 · 扫码查看公开档案文字';
 if(!box.firstElementChild)box.textContent='页面二维码生成失败，可保存离线页面';
}
switchQrButton.onclick=()=>{shareHtmlMode=!shareHtmlMode;renderShareQr()};
saveHtmlButton.onclick=()=>{if(!shareUrl.startsWith('data:text/html;base64,')){toast('分享页尚未生成');return}const a=document.createElement('a');a.href=shareUrl;a.download='喵化协议-个人档案.html';a.click()};
document.querySelector('#profile-export').onclick=()=>{const password=document.querySelector('#transfer-password').value,nickname=document.querySelector('#transfer-nickname').value.trim();if(password.length<8){toast('密码至少 8 个字符');return}document.querySelector('#transfer-password').value='';send('profile.export',{nickname,password})};
document.querySelector('#profile-import').onclick=()=>{const password=document.querySelector('#transfer-password').value,nickname=document.querySelector('#transfer-nickname').value.trim();if(password.length<8||!nickname){toast('填写档案昵称和至少 8 字符的密码');return}document.querySelector('#transfer-password').value='';send('profile.import',{nickname,password})};
document.querySelector('#share-close').onclick=()=>shareModal.hidden=true;
shareModal.onclick=e=>{if(e.target===shareModal)shareModal.hidden=true};
document.querySelector('#share-copy').onclick=()=>send('clipboard.set',{text:shareData});

document.querySelector('#share-save').onclick=()=>{
 const svg=document.querySelector('#share-qr svg'),path=svg?.querySelector('path');
 const extent=Number(svg?.getAttribute('viewBox')?.split(/\s+/)[2]);
 if(!path||!Number.isFinite(extent)||extent<=0){toast('二维码尚未生成，请重新打开分享海报');return}
 const canvas=document.createElement('canvas');canvas.width=760;canvas.height=1280;const ctx=canvas.getContext('2d');
 if(!ctx){toast('无法创建海报图片');return}
 const von=state.faction==='von',neutral=state.faction==='neutral';
 ctx.fillStyle=von?'#10221b':neutral?'#edf5f8':'#f8eef9';ctx.fillRect(0,0,760,1280);
 ctx.fillStyle=von?'#dcf8e8':'#382e43';ctx.textAlign='center';
 ctx.font='bold 35px Segoe UI';ctx.fillText('喵化协议 · MEOW PROTOCOL',380,88);
 ctx.font='bold 49px Segoe UI';ctx.fillText((state.profile?.nickname||'喵友').slice(0,16),380,168);
 ctx.font='27px Segoe UI';ctx.fillText(factionLabel(state.faction),380,218);
 ctx.font='23px Segoe UI';ctx.fillText(document.querySelector('#share-growth').textContent,380,280);
 ctx.font='20px Segoe UI';[...document.querySelectorAll('#share-badges span')].slice(0,3).forEach((el,i)=>ctx.fillText(el.textContent,380,335+i*40));
 ctx.fillStyle='#fff';ctx.fillRect(100,465,560,560);
 ctx.save();ctx.translate(110,475);ctx.scale(540/extent,540/extent);ctx.fillStyle='#26333d';ctx.fill(new Path2D(path.getAttribute('d')));ctx.restore();
 ctx.fillStyle=von?'#dcf8e8':'#382e43';ctx.font='19px Segoe UI';ctx.fillText(shareHtmlMode?'扫码查看离线档案页':'扫码查看个人档案文字',380,1060);
 ctx.fillText((state.profile?.signature||'代码保持严谨，生活允许卖萌。').slice(0,38),380,1120);
 ctx.font='16px Segoe UI';ctx.fillText('创作者：梦寻 Luminous · 梦行团队 DreamWalk',380,1220);
 const a=document.createElement('a');a.download='喵化协议-个人海报.png';a.href=canvas.toDataURL('image/png');a.click();
};
const inputGroup=group('settings-input','⌨','输入与转换','模式与逐应用分流');
const modeCard=document.createElement('div');modeCard.className='card flat';
modeCard.innerHTML='<h3>输入模式</h3><p class="settings-note">关闭：不自动处理。基础模式：尝试记事本与安全兼容的经典文本框。内置输入法：由喵化输入法处理所有允许的应用，基础适配自动停用；请在目标应用的语言栏选择喵化输入法。</p>';
modeCard.appendChild(document.getElementById('home-modes'));
inputGroup.querySelector('.sg-body').appendChild(modeCard);
const diagnoseButton=document.createElement('button');diagnoseButton.className='btn';diagnoseButton.textContent='检查后缀转换';diagnoseButton.onclick=()=>send('input.diagnose');modeCard.appendChild(diagnoseButton);
const diagnoseOutput=document.createElement('p');diagnoseOutput.className='settings-note';diagnoseOutput.setAttribute('role','status');modeCard.appendChild(diagnoseOutput);
chrome.webview.addEventListener('message',event=>{const m=typeof event.data==='string'?JSON.parse(event.data):event.data;if(m.type==='input.diagnosis')diagnoseOutput.textContent='最近记录 · '+m.payload});

const cadenceSettings=document.createElement('div');cadenceSettings.className='card flat';
cadenceSettings.innerHTML='<h3>后缀添加方式</h3><p class="settings-note">正常：每个完整句前加一次；更多：逗号、顿号、分号、冒号和句末标点前都加；随机：从这些标点中随机选取。代码和网址仍会受保护。</p><div class="actions" id="settings-cadence"><button class="chip" data-settings-cadence="normal">正常</button><button class="chip" data-settings-cadence="more">更多 · 每个标点</button><button class="chip" data-settings-cadence="random">随机</button></div>';
inputGroup.querySelector('.sg-body').appendChild(cadenceSettings);
cadenceSettings.querySelectorAll('[data-settings-cadence]').forEach(button=>button.onclick=()=>send('style.cadence.set',{cadence:button.dataset.settingsCadence}));
const routeCard=[...document.querySelectorAll('#page-input .card')].find(c=>c.textContent.includes('应用路由'));
if(routeCard){
 const diagnostic=routeCard.querySelector('.diagnostic');
 if(diagnostic)diagnostic.textContent='基础模式处理安全兼容的经典文本框；内置输入法模式处理所有允许的应用。IDE、终端、数据库和密码框始终原样放行。';
 inputGroup.querySelector('.sg-body').appendChild(routeCard);
}
const appLink=document.createElement('button');appLink.className='btn';appLink.textContent='管理逐应用路由';appLink.onclick=()=>{navigate('app-routes');send('input.apps.list')};
inputGroup.querySelector('.sg-body').appendChild(appLink);

const privacyGroup=group('settings-privacy','🛡','隐私与安全','代码保护、最近修改与本地数据');
const safetyCard=document.querySelector('#more-safety');
if(safetyCard){
 safetyCard.className='card settings-safety';
 const close=safetyCard.querySelector('[data-more-close]');if(close)close.remove();
 const head=safetyCard.querySelector('.page-head');if(head)head.querySelector('h3').textContent='安全与隐私';
 privacyGroup.querySelector('.sg-body').appendChild(safetyCard);
}
const historyLink=document.createElement('button');historyLink.className='btn';historyLink.textContent='查看最近修改（跨应用恢复）';historyLink.onclick=()=>{navigate('history');send('replacement.list')};
privacyGroup.querySelector('.sg-body').appendChild(historyLink);

const apiGroup=group('settings-api','⇄','API 与提示','可选：导入 OpenAI 兼容接口，为聊天室生成回复建议，为主页生成趣味提醒');
apiGroup.querySelector('.sg-body').innerHTML='<div class="card flat"><div class="grid two"><label>接入模板<select class="input" id="api-template"><option value="openai">OpenAI</option><option value="deepseek">DeepSeek</option><option value="ollama">Ollama（本机）</option><option value="custom">自定义</option></select></label><label>模型<input class="input" id="api-model" placeholder="例如 gpt-4o-mini"></label><label>接口地址<input class="input" id="api-endpoint" placeholder="https://…/v1/chat/completions"></label><label>API Key<input type="password" class="input" id="api-key" autocomplete="off" placeholder="只保存在本机浏览器存储"></label></div><div class="actions" style="margin-top:10px"><button class="btn primary" id="api-save">保存接口</button><button class="btn" id="api-copy">复制接入模板</button></div><p class="settings-note" id="api-scope">使用范围：仅在你点击“提示回复”时发送最近对话与草稿；不自动发送聊天消息，不上传本地统计。API Key 仅存本机，不进入安装包。离线喵语转码不会调用 API。</p></div>';
const apiPresets={openai:{endpoint:'https://api.openai.com/v1/chat/completions',model:'gpt-4o-mini'},deepseek:{endpoint:'https://api.deepseek.com/chat/completions',model:'deepseek-chat'},ollama:{endpoint:'http://127.0.0.1:11434/v1/chat/completions',model:'qwen2.5'},custom:{endpoint:'',model:''}};
let activeApi=null,apiEdited=false;
const pendingApi=new Map();
let nextApi=0;
const field=id=>document.querySelector('#api-'+id);
function loadApiConfig(){return activeApi}
function normalizeApi(input){
 const url=new URL(String(input.endpoint??input.baseURL??input.base_url??'').trim());
 if(url.protocol!=='https:' && !(url.protocol==='http:'&&['localhost','127.0.0.1','[::1]'].includes(url.hostname)))throw Error('请使用 HTTPS 或本机 HTTP 地址');
 if(url.username||url.password||url.search||url.hash)throw Error('接口地址不能包含凭据、查询参数或片段');
 const path=url.pathname.replace(/\/+$/,'');
 url.pathname=path.endsWith('/chat/completions')?path:(path||'/v1')+'/chat/completions';
 const model=String(input.model??'').trim(),key=String(input.key??input.apiKey??input.api_key??'').trim();
 if(!model||/[\r\n]/.test(key))throw Error('请检查模型和 API Key');
 return {endpoint:url.href,model,key,template:Object.hasOwn(apiPresets,input.template)?input.template:'custom'};
}
function readApi(){return normalizeApi(Object.fromEntries(['template','model','endpoint','key'].map(k=>[k,field(k).value])))}
function fillApi(cfg){for(const k of ['template','model','endpoint','key'])field(k).value=cfg[k]||''}
function apiChat(cfg,messages,temperature){
 const n=String(++nextApi);
 return new Promise((resolve,reject)=>{
 const timer=setTimeout(()=>{pendingApi.delete(n);reject(Error('请求超时'))},30000);
 pendingApi.set(n,m=>{clearTimeout(timer);if(m.error)return reject(Error(m.error));
 try{const out=JSON.parse(m.body)?.choices?.[0]?.message?.content;if(typeof out!=='string'||!out.trim())throw Error();resolve(out.trim())}catch{reject(Error('模型返回格式不兼容'))}});
 send('api.chat',{n,endpoint:cfg.endpoint,key:cfg.key,body:JSON.stringify({model:cfg.model,messages,temperature})});
 });
}
const apiStatus=field('scope');
apiStatus.setAttribute('role','status');
apiStatus.textContent='测试连接会向所填接口发送一条测试消息。聊天提示会发送最近对话和草稿。';
apiGroup.addEventListener('input',()=>apiEdited=true);
field('template').onchange=e=>{apiEdited=true;fillApi({...apiPresets[e.target.value],template:e.target.value,key:''})};
field('save').onclick=()=>{try{const cfg=readApi();send('api.save',{config:JSON.stringify(cfg)})}catch(e){apiStatus.textContent=e.message}};
field('copy').onclick=()=>{send('clipboard.set',{text:JSON.stringify({endpoint:field('endpoint').value,model:field('model').value},null,2)});toast('模板已复制')};
const importFile=document.createElement('input');importFile.type='file';importFile.accept='.json,application/json';
importFile.onchange=async()=>{try{const f=importFile.files[0];if(!f)return;if(f.size>65536)throw Error('配置文件过大');const cfg=normalizeApi(JSON.parse(await f.text()));fillApi(cfg);apiEdited=true;apiStatus.textContent='已导入，请核对接口地址后测试并保存'}catch(e){apiStatus.textContent='导入失败，请检查 JSON、接口地址和模型'}finally{importFile.value=''}};
function apiButton(label,click){const b=document.createElement('button');b.className='btn';b.textContent=label;b.onclick=click;field('save').parentElement.appendChild(b);return b}
apiButton('导入 JSON',()=>importFile.click());
const probe=apiButton('测试连接',async()=>{probe.disabled=true;apiStatus.textContent='正在测试…';try{const cfg=readApi();await apiChat(cfg,[{role:'user',content:'Reply OK'}],0);apiStatus.textContent='连接成功 · '+cfg.model+'，已收到模型回复'}catch(e){apiStatus.textContent='连接失败 · '+e.message}finally{probe.disabled=false}});
fillApi({...apiPresets.openai,template:'openai'});
chrome.webview.addEventListener('message',event=>{const m=typeof event.data==='string'?JSON.parse(event.data):event.data;
 if(m.type==='api.result'){pendingApi.get(m.n)?.(m);pendingApi.delete(m.n)}
 if(m.type==='api.config'){if(m.error){apiStatus.textContent=m.error;return}if(m.config){try{activeApi=normalizeApi(JSON.parse(m.config));if(m.saved||!apiEdited)fillApi(activeApi);if(m.saved)apiStatus.textContent='已保存，首页提醒和聊天室已使用此配置'}catch{apiStatus.textContent='配置无法读取，请重新导入'}}else{try{const old=localStorage.getItem('meow-api-config');if(old){activeApi=normalizeApi(JSON.parse(old));if(!apiEdited)fillApi(activeApi)}}catch{}}}
});
send('api.get');
const systemGroup=group('settings-system','⌘','快捷键与关于','全局快捷键、托盘、退出与开源依赖');
if(shortcutCard)systemGroup.querySelector('.sg-body').appendChild(shortcutCard);
if(behaviorCard)systemGroup.querySelector('.sg-body').appendChild(behaviorCard);
const aboutSource=document.querySelector('#more-about');
if(aboutSource){
 const copy=document.createElement('div');copy.className='diagnostic';
 copy.innerHTML=aboutSource.querySelector('.diagnostic').innerHTML+'<br><br>输入法核心：RIME / librime（BSD-3-Clause）· 小狼毫 Weasel（GPL-3.0）<br>统一安装包保留第三方许可证，桌面端与喵化规则独立开发。';
 systemGroup.querySelector('.sg-body').appendChild(copy);
}
const guideButton=document.createElement('button');guideButton.className='btn';guideButton.textContent='新手引导';guideButton.onclick=()=>showOnboard(0);systemGroup.querySelector('.sg-body').appendChild(guideButton);
document.querySelectorAll('[data-open-url]').forEach(b=>b.onclick=()=>send('open.url',{url:b.dataset.openUrl}));
document.querySelectorAll('[data-copy-email]').forEach(b=>b.onclick=()=>{send('clipboard.set',{text:b.dataset.copyEmail});toast('邮箱已复制')});
const oldInputPage=document.querySelector('#page-input');if(oldInputPage)oldInputPage.style.display='none';
document.querySelector('#page-more')?.remove();
document.querySelector('#page-about')?.remove();
function currentStyleId(){
 const s=state.style||{};const suffix=String(s.suffix||'');
 if(suffix==='喵')return s.repeat===2?'double-meow':'single-meow';
 if(suffix==='汪')return s.repeat===2?'double-woof':'single-woof';
 if(suffix==='呜～'||suffix==='呜')return 'woo';
 return '';
}
function refreshStyleButtons(){
 const id=currentStyleId();
 document.querySelectorAll('[data-style-id]').forEach(b=>b.classList.toggle('active',b.dataset.styleId===id));
}
const woo=document.querySelector('#page-convert [data-style-id="woo"]');
if(woo){
 const moreStyle=document.createElement('button');moreStyle.className='chip';moreStyle.textContent='更多';moreStyle.onclick=openStyleModal;
 woo.after(moreStyle);
}
const cadenceQuick=document.createElement('div');cadenceQuick.className='cadence-quick';
cadenceQuick.innerHTML='<span>标点添加方式</span><button class="chip" data-cadence="normal">正常 · 整句</button><button class="chip" data-cadence="more">更多 · 每个标点前</button><button class="chip" data-cadence="random">随机 · 标点前</button>';
document.querySelector('#page-convert .style-row')?.after(cadenceQuick);
cadenceQuick.querySelectorAll('[data-cadence]').forEach(button=>button.onclick=()=>send('style.cadence.set',{cadence:button.dataset.cadence}));
const quickList=document.querySelector('#page-home .quick-list');
if(quickList){
 quickList.innerHTML='<div class="card home-panel">'+
  '<div class="home-panel-head"><div><b id="home-faction-name">喵友</b><small id="home-faction-desc">今日状态</small></div><span class="tag" id="home-mode-label">内置输入法</span></div>'+
  '<div class="home-stats"><div><small id="home-label-1">累计喵喵</small><strong id="home-meows">0</strong></div><div><small id="home-label-2">虚拟头发</small><strong id="home-hair">100,000</strong></div><div><small id="home-label-3">成就</small><strong id="home-achievement">0/48</strong></div></div>'+
  '<div class="home-quick">'+
   '<button data-page-jump="convert"><b>快速转换</b><small>批量喵化或还原</small></button>'+
   '<button data-page-jump="cipher"><b>喵语密电</b><small>公开或私人密文</small></button>'+
   '<button id="home-mode-switch"><b>输入模式</b><small>点击切换：关闭 / 基础 / 内置输入法</small></button>'+
   '<button data-page-jump="chat"><b>聊天室</b><small>官方频道 / 喵语</small></button>'+
   '<button id="profile-share-home"><b>分享个人资料</b><small>昵称 / 成就 / 二维码海报</small></button>'+
   '<button data-home-reminder data-low="2"><b>喵一句</b><small>随机提醒 / API</small></button>'+
   '<button data-page-jump="history" data-low="1"><b>最近修改</b><small>跨应用恢复</small></button>'+
  '</div>'+
  '<div class="home-style"><button class="chip" id="home-style-more" aria-haspopup="dialog">个性化后缀 · 更多设置</button><b id="current-style">喵 × 1 · 标点前</b></div><div class="home-side-extra"><div class="label"><b>聊天室</b><small>最近消息</small></div><div id="home-chat-preview" class="home-chat-preview"></div></div></div>';
 quickList.querySelectorAll('[data-page-jump]').forEach(b=>b.onclick=()=>{navigate(b.dataset.pageJump);if(b.dataset.pageJump==='history')send('replacement.list')});
 quickList.querySelector('#home-mode-switch').onclick=()=>{const next=state.inputMode==='off'?'basic':state.inputMode==='basic'?'hybrid':'off';send('input.mode.set',{mode:next})};
 quickList.querySelector('#home-style-more').onclick=openStyleModal;
 quickList.querySelector('#profile-share-home').onclick=()=>send('profile.share');
 const reminder=quickList.querySelector('[data-home-reminder]');if(reminder)reminder.onclick=homeReminder;
 function tuneHomeQuick(){const q=quickList.querySelector('.home-quick');if(!q)return;q.classList.toggle('compact-1',innerWidth<1100);q.classList.toggle('compact-2',innerWidth<850)}
 tuneHomeQuick();addEventListener('resize',tuneHomeQuick);
 const homeLower=document.createElement('div');homeLower.className='home-lower';
 homeLower.innerHTML='<div class="card"><div class="label"><b>最近点亮</b><small>当前派别</small></div><div id="home-recent" class="home-recent"></div></div><div class="card"><div class="label"><b>小提示</b><small>快速上手</small></div><p class="settings-note">基础模式适合记事本；内置输入法模式适合微信、浏览器和 Word。</p></div>';
 document.querySelector('#page-home .cat-home').after(homeLower);
}
const homeCopy={
 turing:['今天也要好好说话，慢慢来。','代码可以严谨，生活不必。','如果今天很累，就先喵一声。','先保存，再折腾。','别忘了喝水，也别忘了抬头看看窗外。','头发很珍贵，别一口气献完。','内置输入法可在多种应用中添加后缀。','把难事拆小一点，就没那么吓人。','今天写下的每一行，都算数。','不会写的时候，先去走两步。','你可以不完美，但可以先完成。','猫不解释，猫只陪伴。','遇到报错，先读第一行。','把想说的话，认真说完。','世界很吵，喵一句就好。'],
 von:['逻辑保持严谨，实验允许失控。','先验证，再献祭。','冯派不喵，冯派只讲证据。','头发是耗材，结论不是。','今天也要把边界条件想清楚。','可以汪一声，但别写未定义行为。','实验记录比灵感更可靠。','如果无法复现，就还不是结论。','把复杂问题拆成可验证的小步。','留一根头发给下一次实验。','严谨不是冷漠，是尊重事实。','冯派也有柔软的肚子。','先备份，再做破坏性测试。','汪一下，继续推导。','世界很吵，证据说话。'],
 neutral:['保持好奇，也保持中立。','不急着站队，先听完。','观察、尝试、再决定。','中立不是没有立场，是保留判断。','今天也可以什么都不选。','把两边的理由都听一遍。','探索比结论更有趣。','偶尔走中间，偶尔绕远路。','不喵不汪，也可以很好。','先看看，再说话。','留一点空白给意外。','你可以慢一点。','世界不是非黑即白。','保持距离，也保持善意。','今天适合安静地观察。']};
function currentHomeCopy(){const s=String((state.style||{}).suffix||'');const key=s==='汪'?'von':s==='喵'?'turing':(s==='呜'||s==='呜～')?'neutral':state.faction;return homeCopy[key]||homeCopy.turing}
let homeCopyIndex=Math.floor(Date.now()/86400000)%currentHomeCopy().length;let lastStyleSuffix='';
function setHomeCopy(text){const el=document.querySelector('#cat-speech');if(el)el.textContent=text}
async function homeReminder(){
 const cfg=loadApiConfig();const el=document.querySelector('#cat-speech');
 if(!cfg||!cfg.endpoint){setHomeCopy(currentHomeCopy()[homeCopyIndex++%currentHomeCopy().length]);return}
 setHomeCopy('喵…正在想一句提醒');
 try{
  const out=await apiChat(cfg,[{role:'system',content:'Write one short playful Chinese reminder for a desktop app home page. Max 40 Chinese characters, no quotes.'},{role:'user',content:'给我一句今天的喵提醒'}],0.9);setHomeCopy(String(out).trim().slice(0,80));
 }catch(error){setHomeCopy(currentHomeCopy()[homeCopyIndex++%currentHomeCopy().length]);toast('API 提醒失败：'+error.message)}
}
const catButton=document.querySelector('#cat-button');if(catButton)catButton.onclick=homeReminder;
const catSpeech=document.querySelector('#cat-speech');if(catSpeech){catSpeech.style.cursor='pointer';catSpeech.onclick=homeReminder;setHomeCopy(currentHomeCopy()[homeCopyIndex])}
const sacrifice=document.querySelector('[data-sacrifice]');
if(sacrifice){
 sacrifice.textContent='献祭 1 根';sacrifice.id='hair-sacrifice-button';
 sacrifice.dataset.sacrifice='1';
 sacrifice.parentElement.querySelectorAll('[data-sacrifice]').forEach(el=>{if(el!==sacrifice)el.remove()});
 sacrifice.onclick=()=>send('faction.sacrifice',{amount:1});
}
const sacrificeCount=document.createElement('small');sacrificeCount.id='hair-sacrifice-count';
const profileHair=document.querySelector('#profile-hair');
if(profileHair)profileHair.after(sacrificeCount);
function sacrificeRemaining(){
 const p=state.profile||{};const now=Math.floor(Date.now()/1000);
 const start=Number(p.hairSacrificeWindowStart||0),used=Number(p.hairSacrificeWindowCount||0);
 const limit=Number(p.hairSacrificeLimit||10),window=Number(p.hairSacrificeWindowSeconds||60);
 return start&&now-start<window?Math.max(0,limit-used):limit;
}
function refreshSacrificeUI(){
 const p=state.profile||{};const remain=sacrificeRemaining();
 const note=document.querySelector('#hair-sacrifice-count');
 if(note)note.textContent='累计主动献祭 '+(p.hairSacrifices||0).toLocaleString()+' 次 · 本分钟剩余 '+remain+' 次';
 const btn=document.querySelector('#hair-sacrifice-button');
 if(btn){btn.disabled=remain<=0;btn.title=remain<=0?'本分钟献祭次数已用完，请稍后再试':'献祭 1 根'}
}
setInterval(refreshSacrificeUI,5000);
const tabs=document.createElement('div');tabs.className='actions faction-tabs';
document.querySelector('#page-profile .page-head [data-page-jump="settings"]')?.remove();
tabs.innerHTML='<button class="chip" data-archive="turing">图灵派</button><button class="chip" data-archive="von">冯·诺依曼派</button><button class="chip" data-archive="neutral">中立派</button>';
document.querySelector('#page-profile .page-head').after(tabs);
const archiveSummary=document.createElement('div');archiveSummary.id='archive-summary';archiveSummary.className='diagnostic';archiveSummary.style.margin='0 0 14px';
tabs.after(archiveSummary);

const details=document.querySelector('#page-profile details');
const achievementsPage=makePage('achievements');
achievementsPage.innerHTML='<h2>全部成就</h2><p class="muted">按派别分别记录；解锁时间只保存在本地。</p><div class="actions faction-tabs" id="all-achievement-tabs"><button class="chip" data-archive="turing">图灵派</button><button class="chip" data-archive="von">冯·诺依曼派</button><button class="chip" data-archive="neutral">中立派</button></div><div id="all-achievements-summary" class="diagnostic" style="margin:0 0 14px"></div><div class="achievement-grid" id="achievement-grid"></div>';
achievementsPage.prepend(backButton());
if(details){
 const viewAll=document.createElement('button');viewAll.className='btn';viewAll.textContent='查看全部成就';viewAll.onclick=()=>navigate('achievements');
 details.replaceWith(viewAll);
}
const allTabs=document.querySelector('#all-achievement-tabs');
let archive=null;

function timeText(stamp){
 if(!stamp)return '早期解锁';
 const d=new Date(Number(stamp)*1000);
 return d.toLocaleString('zh-CN',{year:'numeric',month:'2-digit',day:'2-digit',hour:'2-digit',minute:'2-digit'});
}
renderAchievements = function(){
 if(!state.profile)return;
 const faction=archive||state.faction;
 const on=unlockedFor(faction),times=timesFor(faction),byId=new Map(achievements.map(a=>[a[0],a]));
 function card(a){
  const e=document.createElement('div');e.className='achievement '+(on.has(a[0])?'on':'');e.dataset.faction=faction;
  e.innerHTML='<span class="badge"></span><b></b><small></small><span class="difficulty-label"></span><span class="unlock-time"></span>';
  e.querySelector('.badge').textContent=on.has(a[0])?a[3]:'○';
  e.querySelector('b').textContent=a[1];
  e.querySelector('small').textContent=a[2];
  e.querySelector('.unlock-time').textContent=on.has(a[0])?(times[a[0]]?'解锁于 '+timeText(times[a[0]]):'早期解锁（旧版数据）'):'未解锁';
  return e;
 }
 const all=document.querySelector('#achievement-grid');all.innerHTML='';
 const difficulty=id=>/50000|endless|civilization|no_hair|hair_debt|von_5000|dual_500/.test(id)?3:/1024|1000|500|guardian|veteran|three_routes|sacrifice_100/.test(id)?2:1;
 const ordered=definitionsFor(faction).slice().sort((a,b)=>Number(on.has(b[0]))-Number(on.has(a[0]))||(on.has(a[0])?Number(times[b[0]]||0)-Number(times[a[0]]||0):difficulty(a[0])-difficulty(b[0]))||a[1].localeCompare(b[1],'zh-CN'));
 for(const a of ordered){const element=card(a);const rank=difficulty(a[0]);element.dataset.difficulty=String(rank);element.querySelector('.difficulty-label').textContent=['','入门','进阶','长期目标'][rank];all.appendChild(element)}
 const recent=document.querySelector('#recent-grid');recent.innerHTML='';
 const recentIds=(state.factionRecent&&state.factionRecent[faction])||[];
 let shown=0;
 for(const id of recentIds){if(shown>=3)break;if(byId.has(id)&&scopeMatches(id,faction)){recent.appendChild(card(byId.get(id)));++shown}}
 if(!recent.children.length)recent.innerHTML='<div class="diagnostic">这一派还没有最近点亮的成就，去完成第一次转换吧。</div>';
};
function renderArchive(){
 if(!state.profile)return;
 const faction=archive||state.faction;const stats=state.factionStats||{};const cards=document.querySelectorAll('#page-profile>.grid>.card');
 tabs.querySelectorAll('button').forEach(b=>b.classList.toggle('active',b.dataset.archive===faction));
 allTabs.querySelectorAll('button').forEach(b=>b.classList.toggle('active',b.dataset.archive===faction));
 const defs=definitionsFor(faction),on=unlockedFor(faction);
 const earned=defs.filter(a=>on.has(a[0])).length,total=defs.length;
 const countText=earned+' / '+total+' 项';
 const ac=document.querySelector('#achievement-count');if(ac)ac.textContent=countText+'成就';
 const as=document.querySelector('#all-achievements-summary');if(as)as.textContent='当前查看：'+factionLabel(faction)+' · '+earned+' / '+total+' 项成就';
 if(archiveSummary)archiveSummary.textContent='当前查看：'+factionLabel(faction)+' · '+earned+' / '+total+' 项成就';
 let limit=document.getElementById('switch-limit');
 if(!limit){limit=document.createElement('small');limit.id='switch-limit';document.querySelector('.settings-factions')?.appendChild(limit)}
 if(limit)limit.textContent='今日还可切换 '+Math.max(0,state.switchesRemaining??3)+' 次 · 每天最多 3 次';
 if(cards.length>=3){
  cards[0].style.display=faction==='von'?'':'none';cards[1].style.display=faction==='turing'?'':'none';cards[2].style.display=faction==='neutral'?'':'none';
  cards.forEach(c=>c.style.gridColumn='');
  const visible=faction==='von'?0:faction==='turing'?1:2;
  if(cards[visible])cards[visible].style.gridColumn='1/-1';
 }
 const pm=document.querySelector('#profile-meows');if(pm)pm.textContent=(stats.turingMeows||0).toLocaleString();
 refreshSacrificeUI();
 const pp=document.querySelector('#profile-power');if(pp)pp.textContent=(stats.exploration||0).toLocaleString();
 if(cards[2]){const small=cards[2].querySelector('small');if(small)small.textContent='中立派探索值';}
}
function selectArchive(faction){archive=faction;renderArchive();renderAchievements()}
tabs.querySelectorAll('button').forEach(b=>b.onclick=()=>selectArchive(b.dataset.archive));
allTabs.querySelectorAll('button').forEach(b=>b.onclick=()=>selectArchive(b.dataset.archive));
const baseRender=render;
const sideInputHint=document.createElement('div');sideInputHint.id='side-input-hint';sideInputHint.className='side-input-hint';document.querySelector('.side-foot')?.appendChild(sideInputHint);
let lastFaction=state.faction;
render=()=>{
 const cadence=state.style?.cadence||'normal';
 const cadenceSelect=document.querySelector('#style-cadence');if(cadenceSelect)cadenceSelect.value=cadence;
 baseRender();
 cadenceQuick.querySelectorAll('[data-cadence]').forEach(button=>button.classList.toggle('active',button.dataset.cadence===cadence));
 cadenceSettings.querySelectorAll('[data-settings-cadence]').forEach(button=>button.classList.toggle('active',button.dataset.settingsCadence===cadence));
 const currentStyle=document.querySelector('#current-style');if(currentStyle)currentStyle.textContent=(state.style?.suffix||'喵')+' × '+(state.style?.repeat||1)+' · '+({normal:'整句',more:'每个标点前',random:'随机标点前'}[cadence]||'整句');
 refreshStyleButtons();
 const nowSuffix=String((state.style||{}).suffix||'');if(catSpeech&&nowSuffix!==lastStyleSuffix){lastStyleSuffix=nowSuffix;catSpeech.textContent=currentHomeCopy()[homeCopyIndex%currentHomeCopy().length]}
 if(lastFaction!==state.faction){lastFaction=state.faction;archive=null;}
 renderArchive();
 if(!state.profile)return;
 const faction=state.faction;const hair=state.profile.hair??100000;const stats=state.factionStats||{};
 const sidebarName=document.querySelector('#sidebar-name');if(sidebarName)sidebarName.textContent=state.profile.nickname||'喵友';
 const transferNick=document.querySelector('#transfer-nickname');if(transferNick&&document.activeElement!==transferNick)transferNick.value=state.profile.nickname||'喵友';
 const sidebarSub=document.querySelector('#sidebar-sub');if(sidebarSub)sidebarSub.textContent=factionLabel(faction);
 const label=modeLabel();
 for(const id of ['home-mode-label']){const el=document.getElementById(id);if(el)el.textContent=label;}
 const side=document.querySelector('#side-state');if(side)side.textContent=state.inputMode==='off'||!state.integration?.enabled?'自动喵化已关闭':state.integration?.paused?'自动喵化已暂停':state.integration?.programmingMode?'编程模式 · 保持原文':label+'运行中';
 const sideHint=document.querySelector('#side-input-hint');if(sideHint)sideHint.textContent=state.inputMode==='hybrid'?(state.imeAvailable?'内置输入法可用 · 请在目标应用选择喵化输入法':'内置输入法未就绪 · 外部应用暂不可用'):state.inputMode==='basic'?'基础适配可用 · 适用于记事本和经典文本框':'自动输入已关闭';
 const hf=document.querySelector('#home-faction-name');if(hf)hf.textContent=factionLabel(faction);
 const hd=document.querySelector('#home-faction-desc');if(hd)hd.textContent=faction==='von'?'剩余头发与献祭记录':faction==='neutral'?'探索与中立转换':'喵力与累计喵喵';
 const suffix=String((state.style||{}).suffix||'');const hg=document.querySelector('#home-greeting');if(hg)hg.textContent=suffix==='汪'?'，欢迎回来汪':suffix==='喵'?'，欢迎回来喵':'，欢迎回来';
 const sig=document.querySelector('#home-signature');if(sig)sig.textContent=(state.profile.signature||'').trim()||(faction==='von'?'逻辑保持严谨，实验允许失控。':faction==='neutral'?'保持好奇，也保持中立。':'代码保持严谨，生活允许卖萌。');
 const l1=document.querySelector('#home-label-1'),l2=document.querySelector('#home-label-2');
 const v1=document.querySelector('#home-meows'),v2=document.querySelector('#home-hair');
 const defs=definitionsFor(faction),on=unlockedFor(faction),earned=defs.filter(a=>on.has(a[0])).length;
 if(faction==='von'){
  if(l1)l1.textContent='剩余头发';if(v1)v1.textContent=Number(hair).toLocaleString();
  if(l2)l2.textContent='已献祭';if(v2)v2.textContent=(state.profile.hairSacrifices||0).toLocaleString();
 }else if(faction==='neutral'){
  if(l1)l1.textContent='探索值';if(v1)v1.textContent=(stats.exploration||0).toLocaleString();
  if(l2)l2.textContent='中立转换';if(v2)v2.textContent=(stats.neutralConversions||0).toLocaleString();
 }else{
  if(l1)l1.textContent='喵力';if(v1)v1.textContent=(state.profile.meowPower||0).toLocaleString();
  if(l2)l2.textContent='累计喵喵';if(v2)v2.textContent=(stats.turingMeows||0).toLocaleString();
 }
 const hc=document.querySelector('#home-achievement');if(hc)hc.textContent=earned+'/'+defs.length;
 const homeRecent=document.querySelector('#home-recent');
 if(homeRecent){
  homeRecent.replaceChildren();
  const byId=new Map(achievements.map(a=>[a[0],a]));const times=timesFor(faction);let shown=0;
  for(const id of (state.factionRecent&&state.factionRecent[faction])||[]){if(shown>=3)break;if(!byId.has(id)||!scopeMatches(id,faction))continue;const a=byId.get(id);const el=document.createElement('div');el.className='home-mini';el.innerHTML='<span></span><b></b><small></small>';el.querySelector('span').textContent=a[3];el.querySelector('b').textContent=a[1];el.querySelector('small').textContent=times[id]?'解锁于 '+timeText(times[id]):'早期解锁';homeRecent.appendChild(el);++shown}
   if(!shown)homeRecent.innerHTML='<div class="diagnostic">还没有最近点亮的成就。</div>';
 }
 const homeChat=document.querySelector('#home-chat-preview');
 if(homeChat){
  homeChat.replaceChildren();
  const recent=chatMessages.slice(-2);
  if(!recent.length)homeChat.innerHTML='<div class="diagnostic">还没有消息，去聊天室打一声招呼吧。</div>';
  else for(const m of recent){const line=document.createElement('div');line.className='home-chat-line';line.innerHTML='<b></b><span></span>';line.querySelector('b').textContent=m.nick;line.querySelector('span').textContent=m.plain;homeChat.appendChild(line)}
 }
 const ph=document.querySelector('#profile-hair');if(ph)ph.textContent=Number(hair).toLocaleString();
 refreshSacrificeUI();
 const bald=document.getElementById('cat-bald');if(bald)bald.style.display=faction==='von'?'':'none';
 const glasses=document.getElementById('cat-glasses');if(glasses)glasses.style.display=faction==='neutral'?'':'none';
 const strands=hair<=0?0:hair<1000?1:hair<10000?2:hair<30000?3:hair<60000?4:5;
 document.querySelectorAll('#cat-strands [data-strand]').forEach((el,i)=>{el.style.display=i<strands?'':'none'});
 const cap=document.getElementById('hair-caption');
 if(cap)cap.textContent=faction==='von'?(hair<0?'头发透支 '+Math.abs(hair)+' 根':'剩余 '+Number(hair).toLocaleString()+' 根'):'';
 if(communityNotice)communityNotice.hidden=!!state.communityAccepted;
};
if(window.chrome?.webview)chrome.webview.addEventListener('message',event=>{
 const m=typeof event.data==='string'?JSON.parse(event.data):event.data;
 if(m.type==='input.apps.list'){
  const box=document.querySelector('#app-list');if(!box)return;box.replaceChildren();
  for(const rule of m.payload||[]){
   const [exe,route]=rule.split('|');const row=document.createElement('div');row.className='card';
   const text=document.createElement('span');text.textContent=exe+' · '+route;row.appendChild(text);
   const remove=document.createElement('button');remove.className='btn danger';remove.textContent='删除';remove.onclick=()=>send('input.apps.remove',{exe});row.appendChild(remove);
   box.appendChild(row);
  }
  if(!box.children.length)box.innerHTML='<div class="diagnostic">还没有逐应用规则，全部按当前输入模式运行。</div>';
 }
 if(m.type==='replacement.list'){
  const box=document.querySelector('#history-records');if(!box)return;box.replaceChildren();
  for(const r of m.payload||[]){
   const row=document.createElement('div');row.className='card';
   const label=document.createElement('p');label.textContent=new Date(r.time*1000).toLocaleString()+' · '+r.app+' · '+r.status;row.appendChild(label);
   const reveal=document.createElement('button');reveal.className='btn';reveal.textContent='查看内容';reveal.onclick=()=>send('replacement.reveal',{recordId:r.id});row.appendChild(reveal);
   const remove=document.createElement('button');remove.className='btn danger';remove.textContent='删除';remove.onclick=()=>send('replacement.delete',{recordId:r.id});row.appendChild(remove);
   box.appendChild(row);
  }
  if(!box.children.length)box.textContent='暂无修改记录';
 }
 if(m.type==='replacement.reveal'){
  const view=document.querySelector('#history-reveal');if(!view)return;view.hidden=false;view.style.whiteSpace='pre-wrap';view.textContent=m.payload?'修改前：'+m.payload.before+'\n修改后：'+m.payload.after:'该记录已过期或不存在';
 }
 if(m.type==='cipher.result'){const out=document.querySelector('#cipher-output');if(out&&m.payload?.text!==undefined)out.value=m.payload.text;}
 if(m.type==='profile.share'){shareData=m.payload?.data||'';shareSvg=m.payload?.svg||'';shareHtmlSvg=m.payload?.htmlSvg||'';shareUrl=m.payload?.url||'';shareHtmlMode=true;const faction=state.faction;document.querySelector('#share-visual').dataset.faction=faction;document.querySelector('#share-name').textContent=state.profile?.nickname||'喵友';document.querySelector('#share-faction').textContent=factionLabel(faction);const growth=faction==='von'?'剩余头发 '+Number(state.profile?.hair??100000).toLocaleString():faction==='neutral'?'探索值 '+Number(state.factionStats?.exploration||0).toLocaleString():'喵喵数量 '+Number(state.factionStats?.turingMeows||0).toLocaleString();document.querySelector('#share-growth').textContent=growth+' · 已转换 '+Number(state.stats?.conversions||0).toLocaleString()+' 句';const badges=document.querySelector('#share-badges');badges.replaceChildren();const available=new Set(state.factionAchievements?.[faction]||[]);let count=0;for(const id of state.factionRecent?.[faction]||[]){const a=achievements.find(item=>item[0]===id);if(!a||!available.has(id)||!scopeMatches(id,faction))continue;const badge=document.createElement('span');badge.textContent=a[3]+' '+a[1];badges.appendChild(badge);if(++count===3)break}if(!count){const empty=document.createElement('span');empty.textContent='首枚成就，等待点亮';badges.appendChild(empty)}document.querySelector('#share-signature').textContent=state.profile?.signature||'代码保持严谨，生活允许卖萌。';renderShareQr();shareModal.hidden=false;}
 if(m.type==='irc.status'||m.type==='irc.message'||m.type==='irc.users'||m.type==='irc.notice'){handleIrcEvent(m);return}
 if(m.type==='guide.status' && m.payload.required && onboard.hidden)showOnboard();
 if(m.type==='state.changed'||m.type==='state'){render()}
});

const onboard=document.createElement('div');onboard.className='modal-layer';onboard.id='onboard';onboard.hidden=true;
onboard.innerHTML='<div class="modal-card" style="max-width:560px"><div class="modal-head"><b>新手引导</b><button class="modal-close" id="onboard-close">×</button></div><div id="onboard-body"></div><div class="actions" style="margin-top:14px"><button class="btn" id="onboard-prev">上一步</button><button class="btn primary" id="onboard-next">下一步</button><button class="btn" id="onboard-skip">跳过</button></div></div>';
document.body.appendChild(onboard);
const onboardSteps=[
 {title:'先选择你的派别',body:'<p>派别只决定主题和成长徽章，所有主要功能都能使用。之后仍可在设置中切换，数据会保留。</p><div class="onboard-factions"><button class="btn" data-first-faction="turing">图灵派 · 猫系</button><button class="btn" data-first-faction="von">冯·诺依曼派 · 极客</button><button class="btn" data-first-faction="neutral">中立派 · 探索</button></div><p id="first-faction-status" class="settings-note">请选择一个派别继续。</p>'},
 {title:'欢迎来到喵化协议',body:'<p>这是一个本地优先的喵语输入与聊天工具。输入法、转换、密电都在本机完成。</p><ul><li>设置 → 输入与转换：选择关闭 / 基础 / 混合</li><li>微信、QQ、浏览器等外部应用需要先在 Windows 语言栏切换到“喵化输入法”；仅开启内置输入法模式还不够</li><li>基础模式可处理记事本等标准文本框；不配置 API 时核心功能完全离线</li></ul>'},
 {title:'先玩一下主页',body:'<p>点击猫咪或「喵一句」会换一条趣味提醒；配置 API 后由 API 生成。</p><p>「快速转换」可以把整段文字喵化或还原；「喵语密电」支持公开和私人密文。</p>'},
 {title:'加入官方聊天室',body:'<p>聊天室默认频道是 <code>#meowprotocol</code>，点击「连接 Libera」后加入。</p><p>当前使用游客昵称，不保存密码；昵称冲突会自动改号。字母直读和摩斯键盘在「摩斯说明」里。</p>'}
];
let onboardStep=0;
let firstFactionSelected=false;
function renderOnboard(){const b=document.querySelector('#onboard-body');if(!b)return;const s=onboardSteps[onboardStep];b.innerHTML='<h3>'+s.title+'</h3>'+s.body;document.querySelector('#onboard-prev').style.display=onboardStep?'':'none';document.querySelector('#onboard-skip').style.display=onboardStep===0&&!state.factionChosen?'none':'';document.querySelector('#onboard-next').disabled=onboardStep===0&&!state.factionChosen&&!firstFactionSelected;document.querySelector('#onboard-next').textContent=onboardStep===onboardSteps.length-1?'完成':'下一步';b.querySelectorAll('[data-first-faction]').forEach(button=>button.onclick=()=>{firstFactionSelected=true;send('faction.select',{faction:button.dataset.firstFaction});b.querySelectorAll('[data-first-faction]').forEach(x=>x.classList.toggle('active',x===button));b.querySelector('#first-faction-status').textContent='已选择 '+button.textContent+'，可以继续。';document.querySelector('#onboard-next').disabled=false})}
function showOnboard(step){onboardStep=step??(state.factionChosen?1:0);renderOnboard();onboard.hidden=false}
function closeOnboard(){if(!state.factionChosen&&!firstFactionSelected)return;onboard.hidden=true;send('guide.complete')}
document.querySelector('#onboard-next').onclick=()=>{if(onboardStep===0&&!state.factionChosen&&!firstFactionSelected)return;if(onboardStep>=onboardSteps.length-1)closeOnboard();else{onboardStep++;renderOnboard()}};
document.querySelector('#onboard-prev').onclick=()=>{if(onboardStep>0){onboardStep--;renderOnboard()}};
document.querySelector('#onboard-skip').onclick=closeOnboard;
document.querySelector('#onboard-close').onclick=closeOnboard;
onboard.onclick=e=>{if(e.target===onboard)closeOnboard()};
document.querySelector('#guide-button').onclick=()=>showOnboard();

window.addEventListener('popstate',()=>show(location.hash.slice(2)||'home'));
window.addEventListener('keydown',e=>{if(e.altKey&&e.key==='ArrowLeft'){e.preventDefault();history.back()}});
navigate(location.hash.slice(2)||'home',true);
render();
send('state.get');
send('guide.get');
})();

function applyStyleChoice(btn){
 const builtin={'single-meow':{suffix:'喵',repeat:1},'double-meow':{suffix:'喵',repeat:2},'single-woof':{suffix:'汪',repeat:1},'double-woof':{suffix:'汪',repeat:2},'woo':{suffix:'呜～',repeat:1}};
 const preset=builtin[btn.dataset.styleId];
 if(preset){state.style={...state.style,...preset,randomRepeat:false,probability:100};render()}
 send('style.builtin.apply',{styleId:btn.dataset.styleId});
}
document.querySelectorAll('[data-style-id]').forEach(btn=>{btn.onclick=()=>applyStyleChoice(btn)});
