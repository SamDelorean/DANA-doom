-- SPDX-License-Identifier: BSD-3-Clause
-- Original UK1.5 -> card category -> DanaRun -> TRAP #0 -> DANA-doom.
-- Boot sequence taken from DANAboy's tools/diag/danaboy_gb.lua. After launch:
-- reads the statistics DANA-doom leaves at 0x1f00 (src/dana.h), logs UART1,
-- starts a game from the menu (Esc, Enter, Enter, Enter), walks and fires,
-- and saves 2 bpp screenshots.
-- Duration: DANADOOM_FRAMES dana-diag frames after launch (7200).
-- Physical pen/key fields only; every CPU/memory access here is observation.
if _G.DANADOOM_STARTED then return end
_G.DANADOOM_STARTED=true
local RUN=tonumber(os.getenv("DANADOOM_FRAMES") or "7200")
local dest=assert(os.getenv("DANA_LCD_DUMP_DIR"))
local m=manager.machine
local cpu=m.devices[":maincpu"]
local bus=cpu.spaces.program
local log=assert(io.open(dest.."/danarun.txt","w"))
local function say(s) log:write(s.."\n");log:flush() end
local pen=assert(m.ioport.ports[":PEN"]:field(1))
local px=assert(m.ioport.ports[":PENX"]:field(0xffff))
local py=assert(m.ioport.ports[":PENY"]:field(0xffff))
local home
for tag,port in pairs(m.ioport.ports)do
 for name,field in pairs(port.fields)do
  if name=="Home" and (tag==":KEYS" or tag:match("^:EXKEY")) then home=field end
 end
end
assert(home,"Home key not mapped")
local setup={{1900,1960,0x8000,0x8000},{2220,2280,0x8000,0x8000},{2560,2620,0x0600,0x0c00},
 {2900,2960,0xf900,0xf300},{3240,3300,0x8000,0x6600},{3780,3840,0x7a00,0xf200},
 {4210,4270,0x7a00,0xf200},{5010,5070,0x8b00,0xf200}}
local frame,lasthash,cycle=0,nil,0
local keys={}
for tag,port in pairs(m.ioport.ports)do
 for name,field in pairs(port.fields)do
  if tag==":KEYS" or tag:match("^:EXKEY") then keys[name]=field end
 end
end
-- Input after tapping DanaRun (relative frames). Keys by dana-diag port
-- name; pen in host coordinates 0..0xffff over the 560x160 screen.
local typed={}
local names={}
for n,_ in pairs(keys)do names[#names+1]=n end
table.sort(names)
say("KEYNAMES "..table.concat(names,","))
-- Case-insensitive: dana-diag calls it "Left ctrl".
local function findkey(...)
 for _,want in ipairs({...})do
  for n,_ in pairs(keys)do if n:lower()==want:lower() then return n end end
 end
 return nil
end
local function hold(at,name,len)
 if not name then say("KEY_UNMAPPED at "..at);return end
 typed[at]=typed[at]or{};table.insert(typed[at],{name,1})
 typed[at+len]=typed[at+len]or{};table.insert(typed[at+len],{name,0})
end
local K_ESC=findkey("Esc","Escape")
local K_RET=findkey("Return","Enter")
local K_UP=findkey("Up")
local K_LEFT=findkey("Left")
local K_CTRL=findkey("Left Ctrl","Ctrl","Control","LCtrl","Caps Lock")
local K_SPACE=findkey("Space")
local shots={[300]="1_boot",[600]="2_10s",[900]="3_15s",[1500]="4_25s",[2100]="5_35s"}
if os.getenv("DANADOOM_PLAY")~="0" then
 hold(2400,K_ESC,10);shots[2440]="6_menu"
 hold(2500,K_RET,10);shots[2560]="7_new_game"
 hold(2620,K_RET,10);shots[2680]="8_skill"
 hold(2740,K_RET,10)
 shots[3000]="9_level_start"
 hold(3100,K_UP,120);shots[3200]="10_walking"
 hold(3300,K_LEFT,40);shots[3330]="11_turning"
 hold(3400,K_CTRL,30);shots[3410]="12_fire";shots[3440]="13_fire_after"
 hold(3500,K_UP,200);shots[3700]="14_walk2"
 hold(3800,K_SPACE,10);shots[3900]="15_use"
end
for f=4200,RUN-20,600 do shots[f]=shots[f] or ("p_"..f) end
shots[RUN-10]="z_end"
local pens={}
local stats_last=nil
local function stats(tag)
 local S=0x1f00
 if bus:read_u32(S)~=0x444f4f4d then say(string.format("F=%d STATS no_magic %s",frame,tag));return end
 local st={state=bus:read_u32(S+4),frames=bus:read_u32(S+8),tics=bus:read_u32(S+12),wad=bus:read_u32(S+16),
  fps=bus:read_u32(S+20),snd=bus:read_u32(S+24),clk=bus:read_u32(S+28)}
 local t=m.time:as_double()
 local emu_fps=-1
 if stats_last and t>stats_last.t then emu_fps=(st.frames-stats_last.frames)/(t-stats_last.t) end
 say(string.format("F=%d STATS %s t=%.3f state=%d frames=%d tics=%d wad=%d fps_own=%d.%d fps_emulated_time=%.2f samples=%d sysclk=%d",
  frame,tag,t,st.state,st.frames,st.tics,st.wad,st.fps//10,st.fps%10,emu_fps,st.snd,st.clk))
 stats_last={t=t,frames=st.frames}
end
local homeat,tapat,launched=5600,nil,nil
local uart,vec="",nil
local function framebuffer()
 local base=bus:read_u16(0xfffffa00)*65536+bus:read_u16(0xfffffa02)
 if base==0 or base>=0x01000000 then return nil end
 local t,h={},2166136261
 for a=base,base+22398,2 do
  local w=bus:read_u16(a)
  h=((h ~ w)*16777619)&0xffffffff
  t[#t+1]=string.char((w>>8)&255,w&255)
 end
 return table.concat(t),h,base
end
local function capture(why)
 local buf,h,base=framebuffer()
 if not buf then say(string.format("F=%d NO_FB %s",frame,why));return nil end
 local o=assert(io.open(string.format("%s/f_%05d_%s.bin",dest,frame,why),"wb"));o:write(buf);o:close()
 say(string.format("F=%d %s HASH=%08X LSSA=%08X LPICF=%02X LGPMR=%02X PC=%08X",frame,why,h,base,
  bus:read_u8(0xfffffa20),bus:read_u8(0xfffffa33),cpu.state.CURPC.value))
 return buf
end
-- Palm OS still in 1 bpp: category with a single icon (DanaRun).
local function single_icon(buf)
 local first,rest=0,0
 for y=18,95 do
  for x=0,69 do
   if buf:byte(y*70+x+1)~=0 then
    if x<8 then first=first+1 else rest=rest+1 end
   end
  end
 end
 say(string.format("F=%d ICONS first=%d rest=%d",frame,first,rest))
 return first>40 and rest==0
end
_G.DANADOOM_T1=bus:install_write_tap(0xfffff906,0xfffff907,"uart1tx",function(a,d,k)
 if frame>5500 and (k&0xff)~=0 then
  local c=d&0xff
  uart=uart..((c>=32 and c<127) and string.char(c) or (c==10 and "\n" or ""))
  if c==10 or #uart>200 then say("UART "..uart:gsub("\n",""));uart="" end
 end
end)
local function press(x,y)
 px:set_value(x);py:set_value(y);pen:set_value(1);say(string.format("F=%d PEN %04X %04X",frame,x,y))
end
emu.register_frame_done(function()
 frame=frame+1
 for _,e in ipairs(setup)do
  if frame==e[1] then press(e[3],e[4]) end
  if frame==e[2] then pen:clear_value() end
 end
 if homeat and frame==homeat then home:set_value(1);cycle=cycle+1;say("F="..frame.." HOME "..cycle) end
 if homeat and frame==homeat+6 then home:clear_value() end
 if homeat and frame==homeat+250 then
  local buf=capture("category"..cycle)
  if buf and single_icon(buf) then homeat=nil;tapat=frame+20
  elseif cycle<12 then homeat=frame+50 else homeat=nil;say("NO_SINGLE_ICON_CATEGORY") end
 end
 if tapat and frame==tapat then press(0x0be0,0x3300) end
 if tapat and frame==tapat+30 then pen:clear_value();launched=frame;tapat=nil;say("F="..frame.." DANARUN_TAPPED") end
 if launched then
  local f=frame-launched
  for _,e in ipairs(typed[f] or {})do
   if e[2]==1 then keys[e[1]]:set_value(1) else keys[e[1]]:clear_value() end
   say(string.format("F=%d KEY %s %d",frame,e[1],e[2]))
  end
  for _,p in ipairs(pens)do
   if f==p[1] then press(p[3],p[4]) end
   if f==p[2] then pen:clear_value() end
  end
  if shots[f] then capture(shots[f]) end
  if f>=120 and f%300==0 then stats("f"..f) end
  if f%500==0 then say(string.format("F=%d ALIVE PC=%08X SR=%04X",frame,cpu.state.CURPC.value,cpu.state.SR.value)) end
 end
 if (launched and frame>=launched+RUN) or (not launched and not tapat and not homeat and frame>5600) then
  if #uart>0 then say("UART "..uart) end;say("END");m:exit()
 end
end)
