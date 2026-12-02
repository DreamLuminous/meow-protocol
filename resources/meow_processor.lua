-- Local-only, submit-before-transform Rime extension.
-- No global keyboard hook or retrospective deletion is used.
local M = {}
local blocked = {["code.exe"]=true,["devenv.exe"]=true,["cmd.exe"]=true,
 ["powershell.exe"]=true,["pwsh.exe"]=true,["windowsterminal.exe"]=true,
 ["conhost.exe"]=true,["ssms.exe"]=true,["dbeaver.exe"]=true,
 ["datagrip64.exe"]=true,["idea64.exe"]=true,["pycharm64.exe"]=true}
local punctuation = {[46]="。",[33]="！",[63]="？",[44]="，",[59]="；",[58]="："}
local function read(path)
 local file=io.open(path,"rb"); if not file then return nil end
 local text=file:read(65536);file:close();return text
end
local function bool(text,key)
 return text and text:match('"'..key..'"%s*:%s*(%a+)')=="true"
end
local function string_value(text,key)
 local value=text and text:match('"'..key..'"%s*:%s*"(.-)"')
 if value and not value:find("\\") then return value end
 return nil
end
function M.init(env)
 env.buffer=""
 env.root=(os.getenv("LOCALAPPDATA") or "").."\\DreamWalk\\MeowProtocol\\v0.1\\"
 env.notifier=env.engine.context.commit_notifier:connect(function(ctx)
  local text=ctx:get_commit_text() or ""
  env.buffer=(env.buffer..text):sub(-4096)
 end)
end
function M.fini(env) if env.notifier then env.notifier:disconnect() end end
function M.func(key,env)
 local mark=punctuation[key.keycode];if not mark or key:ctrl() or key:alt() or key:release() then return 2 end
 local ctx=env.engine.context
 local app=(ctx:get_property("client_app") or ""):lower()
 if app=="" or blocked[app] or ctx:get_option("ascii_mode") then env.buffer="";return 2 end
 local settings=read(env.root.."settings.json")
 if not settings or not bool(settings,"integrationEnabled") or bool(settings,"paused") or bool(settings,"programmingMode") then return 2 end
 local mode=string_value(settings,"inputMode")
 if mode~="ime" and mode~="hybrid" then return 2 end
 local rules=read(env.root.."input-apps.json") or ""
 local route=nil
 for entry in rules:gmatch('"([^"]+|[^"]+)"') do local exe,value=entry:match("^(.-)|(.+)$");if exe==app then route=value end end
 if route=="disabled" or route=="basic" or (mode=="hybrid" and app=="notepad.exe" and route~="ime") then return 2 end
 local styles=read(env.root.."styles.json")
 local suffix=string_value(styles,"suffix");if not suffix or suffix=="" then return 2 end
 local cadence=string_value(styles,"cadence") or "normal"
 if cadence=="normal" and (mark=="，" or mark=="；" or mark=="：") then return 2 end
 if cadence=="random" and math.random(1,100)>50 then return 2 end
 local count=tonumber(styles:match('"repeat"%s*:%s*(%d+)')) or 1
 local probability=tonumber(styles:match('"probability"%s*:%s*(%d+)')) or 100
 if count<1 or count>5 or probability<0 or probability>100 then return 2 end
 local text=ctx:get_commit_text() or ""
 local sentence=env.buffer..text
 -- A short commit buffer is used only in memory, never logged.
 if sentence=="" or sentence:find("[%{%}%[%]=<>/@\\]") or sentence:find("https?:") or sentence:find("printf") then env.buffer="";return 2 end
 if bool(styles,"dedupe") and sentence:sub(-#suffix)==suffix then env.buffer="";return 2 end
 if math.random(1,100)>probability then env.buffer="";return 2 end
 if string_value(styles,"repeatMode")=="random" then count=math.random(1,count) end
 local addition=suffix:rep(count)
 addition=addition..mark
 ctx:clear();env.engine:commit_text(text..addition);env.buffer=""
 return 1
end
return M
