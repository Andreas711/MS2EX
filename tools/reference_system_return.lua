-- Record what the MVS system ROM does when the cartridge returns to it (0xC00444). Run by capture_system_return.py only.
-- Everything is observed passively, except the pressed buttons and coins of the scenario and MSLUG_RETURN_POKES
-- ("<frame>:<address>:<byte>,...", hexadecimal address and byte), work RAM bytes written when that frame starts, and
-- MSLUG_RETURN_LOAD, a start state that replaces the game's own at the first root wait of MSLUG_RETURN_WAIT_FRAMES: its
-- work RAM without the stack and the system ROM's private bytes, its VRAM, palettes and LSPC registers.
--
-- Output in MSLUG_RETURN_DIR:
--   trace.csv    one line per frame: system variables, credits, frame-root state and the current title / HUD state
--   calls.txt    "<frame> <pixel> <name> <pc>" for every call between the system ROM and the cartridge
--   <tag>.bin    a start state (include/mslug2/runtime/start_state.h): work RAM, BIOS bytes, LSPC state and palettes
--   before_return.bin   the last root wait before a return; frame_<n>.bin: root waits in the requested frames
--   pixels_<frame>.bin  320x224 RGB888 of the period before that frame
--   display_<frame>.bin a start state at the end of that frame
--   card_<frame>.bin    with MSLUG_RETURN_CARD=1: the memory card, at the first state of that frame and whenever it has changed since
-- Frame n of calls.txt is the display period that starts at the n-th frame notifier.
local dir=assert(os.getenv("MSLUG_RETURN_DIR")):gsub("\\","/").."/"
local machine=manager.machine
local cpu=machine.devices[":maincpu"]
local program=cpu.spaces["program"]
local screen=machine.screens[":screen"]
local items=machine.devices[":spritegen"].items
local function item(name) local id=assert(items["0/"..name],"missing MAME item "..name); return emu.item(id) end
local vram=item("m_videoram")
local vram_offset,vram_modulo=item("m_vram_offset"),item("m_vram_modulo")
local anim_counter,anim_frames=item("m_auto_animation_counter"),item("m_auto_animation_frame_counter")
local anim_speed,anim_disabled=item("m_auto_animation_speed"),item("m_auto_animation_disabled")
local fixed_source=item("m_fixed_layer_source")
local fields={coin1=machine.ioport.ports[":AUDIO_COIN"]:field(1),start1=machine.ioport.ports[":edge:joy:START"]:field(1),
    start2=machine.ioport.ports[":edge:joy:START"]:field(4)}
for name,bit in pairs({up=1,down=2,left=4,right=8,a=0x10,b=0x20,c=0x40,d=0x80}) do
    fields[name]=machine.ioport.ports[":edge:joy:JOY1"]:field(bit)
end
-- "<when>:<button>:<frames>" where <when> is a frame, or "r+N" / "r2+N" for N frames after the first / second return.
local events,held={},{}
for when,name,length in (os.getenv("MSLUG_RETURN_EVENTS") or ""):gmatch("([^:,]+):([%w]+):(%d+)") do
    local index,after=when:match("^r(%d*)%+(%d+)$")
    events[#events+1]={at=tonumber(when),index=after and (tonumber(index) or 1),after=tonumber(after),
        name=name,field=fields[name] or error("unknown button "..name),length=tonumber(length)}
end
local pokes={}
for when,address,value in (os.getenv("MSLUG_RETURN_POKES") or ""):gmatch("(%d+):(%x+):(%x+)") do
    pokes[#pokes+1]={at=tonumber(when),address=tonumber(address,16),value=tonumber(value,16)}
end
local pixels_after=tonumber(os.getenv("MSLUG_RETURN_PIXELS") or "0")
local pixel_step=tonumber(os.getenv("MSLUG_RETURN_PIXEL_STEP") or "1")
local stop_returns=tonumber(os.getenv("MSLUG_RETURN_COUNT") or "1")
local stop_after=tonumber(os.getenv("MSLUG_RETURN_AFTER") or "600")
local stop_frame=tonumber(os.getenv("MSLUG_RETURN_STOP") or "20000")
local function range(name)
    local first,last=(os.getenv(name) or ""):match("^(%d+)%-(%d+)$")
    return tonumber(first) or 0,tonumber(last) or -1
end
local pixels_first,pixels_last=range("MSLUG_RETURN_PIXEL_FRAMES")
local display_first,display_last=range("MSLUG_RETURN_DISPLAY_FRAMES")
local wait_first,wait_last=range("MSLUG_RETURN_WAIT_FRAMES")
local boundaries=tonumber(os.getenv("MSLUG_RETURN_BOUNDARIES") or "4")

local function be(values)
    local out={}
    for i=1,#values do out[i]=string.pack(">I2",values[i] & 0xffff) end
    return table.concat(out)
end
local function write_file(name,data) local file=assert(io.open(dir..name,"wb")); file:write(data); file:close() end
local has_card,last_card=os.getenv("MSLUG_RETURN_CARD")=="1",""
local function dump_card(tag)
    local bytes={}
    for i=0,2047 do bytes[#bytes+1]=string.char(program:read_u16(0x800000+i*2) & 0xff) end
    local card=table.concat(bytes)
    if card~=last_card then write_file("card_"..tag..".bin",card); last_card=card end
end
local suppress=false
local frame=0
local bank,shadow,lspc_mode,reload=0,0,0,{0,0}
local function dump(tag)
    suppress=true
    local ram,v={},{}
    for i=0,0x7fff do ram[#ram+1]=program:read_u16(0x100000+i*2) end
    for i=0,0x87ff do v[#v+1]=vram:read(i) end
    local palettes={}
    for which=0,1 do
        program:write_u8(which==0 and 0x3a000f or 0x3a001f,0)
        for i=0,0xfff do palettes[#palettes+1]=program:read_u16(0x400000+i*2) end
    end
    program:write_u8(bank==0 and 0x3a000f or 0x3a001f,0)
    if has_card then dump_card(frame) end
    local function n(value) if value==true then return 1 elseif value==false then return 0 end return value end
    write_file(tag..".bin",be(ram)..string.char(program:read_u8(0xd00046),program:read_u8(0xd00034),program:read_u8(0xd00035),0)
        .."MSDS"..be({1,vram_offset:read(0),vram_modulo:read(0),lspc_mode,reload[1],reload[2],bank,shadow,
        n(fixed_source:read(0)),anim_counter:read(0),anim_frames:read(0),anim_speed:read(0),n(anim_disabled:read(0)),0,0,0})
        ..be(v)..be(palettes))
    suppress=false
end

local load_path=os.getenv("MSLUG_RETURN_LOAD") or ""
local function private(offset)      -- check_system_return.py: STACK and SYSTEM_PRIVATE
    return offset>=0xf010 and offset<0xfd80 or offset>=0xfdbe and offset<0xfdda or offset>=0xfee0 and offset<0xfee8
        or offset>=0xfe80 and offset<0xfe90 or offset>=0xff00 or offset==0xfedc or offset==0xfedd or offset==0xfd81
        or offset==0xfec4
end
local function load_state(path)
    local file=assert(io.open(path,"rb")); local data=file:read("a"); file:close()
    assert(#data==0x10004+36+(0x8800+0x2000)*2 and data:sub(0x10005,0x10008)=="MSDS","not a start state: "..path)
    suppress=true
    for i=0,0xffff do if not private(i) then program:write_u8(0x100000+i,data:byte(i+1)) end end
    local function word(index) return (string.unpack(">I2",data,0x10009+index*2)) end
    vram_offset:write(0,word(1)); vram_modulo:write(0,word(2))
    lspc_mode,reload[1],reload[2]=word(3),word(4),word(5)
    program:write_u16(0x3c0006,lspc_mode); program:write_u16(0x3c0008,reload[1]); program:write_u16(0x3c000a,reload[2])
    bank,shadow=word(6),word(7)
    program:write_u8(shadow==0 and 0x3a0001 or 0x3a0011,0)
    for i=0,0x87ff do vram:write(i,word(16+i)) end
    for which=0,1 do
        program:write_u8(which==0 and 0x3a000f or 0x3a001f,0)
        for i=0,0xfff do program:write_u16(0x400000+i*2,word(16+0x8800+which*0x1000+i)) end
    end
    program:write_u8(bank==0 and 0x3a000f or 0x3a001f,0)
    suppress=false
end

local trace,calls=assert(io.open(dir.."trace.csv","w")),assert(io.open(dir.."calls.txt","w"))
trace:write("frame,request,mode,fd80,timer,credits,slots,startmask,fdb4,select,fec5,returns,director,hud,enable,frameflag\n")
local returns,entries,since_entry,return_frame,period_start=0,0,0,0,0.0
local waiting=false
local function guard(action)
    local ok,message=pcall(action)
    if not ok then print("RETURN_CAPTURE_ERROR "..tostring(message)); machine:exit() end
end
local function note(name)
    calls:write(string.format("%d %d %s %06x\n",frame,math.floor((machine.time:as_double()-period_start)*6000000+0.5),name,
        cpu.state["PC"].value)); calls:flush()
end
local wait_tap=nil
-- The root's wait loop reads these flags all the time, so they are only watched after an entry.
local leaving=false
function watch_waits()
    if wait_tap then return end
    waiting=false
    wait_tap=program:install_read_tap(0x10008a,0x10008d,"return_wait",function(address,data,mask)
        if suppress or ((cpu.state["SR"].value >> 8) & 7)~=0 then return end
        local p=cpu.state["PC"].value
        if p>=0x1650 and p<=0x1656 and address==0x10008c and (mask & 0x00ff)~=0 and not waiting then
            waiting=true
            if load_path~="" and frame>=wait_first and frame<=wait_last then
                guard(function() load_state(load_path) end); load_path=""
            end
            if since_entry<boundaries then
                guard(function() note("ROOT_WAIT"); dump(string.format("wait_%d_%d",entries,since_entry)) end)
            elseif frame>=wait_first and frame<=wait_last then
                guard(function() note("ROOT_WAIT"); dump("frame_"..frame) end)
            elseif leaving then
                guard(function() dump("before_return") end)
            end
            since_entry=since_entry+1
        elseif p>=0x1658 and p<=0x165e and address==0x10008a then waiting=false end
    end)
end
return_taps={}
local function on_fetch(address,name,action)
    return_taps[#return_taps+1]=program:install_read_tap(address,address+1,"return_"..name,function()
        if suppress then return end
        guard(function() note(name); if action then action() end end)
    end)
end
on_fetch(0xc00444,"SYSTEM_RETURN",function()
    if frame<1000 then return end
    returns=returns+1; return_frame=frame
    dump(string.format("return_%d",returns))
end)
on_fetch(0x000122,"USER",function()
    entries=entries+1; since_entry=0
    if frame>=1000 then dump(string.format("user_%d",entries)); waiting=false; watch_waits() end
end)
on_fetch(0x000128,"PLAYER_START")
on_fetch(0x00012e,"DEMO_END")
on_fetch(0x000134,"COIN_SOUND")
return_taps[#return_taps+1]=program:install_write_tap(0x3c0000,0x3c000f,"return_lspc",function(address,data)
    if suppress then return end
    if address==0x3c0006 then lspc_mode=data & 0xffff
    elseif address==0x3c0008 then reload[1]=data & 0xffff
    elseif address==0x3c000a then reload[2]=data & 0xffff end
end)
return_taps[#return_taps+1]=program:install_write_tap(0x3a0000,0x3a001f,"return_latch",function(address,data,mask)
    if suppress or (mask & 0x00ff)==0 then return end
    if address==0x3a000e then bank=0 elseif address==0x3a001e then bank=1
    elseif address==0x3a0000 then shadow=0 elseif address==0x3a0010 then shadow=1 end
end)
print("RETURN_CAPTURE_READY")
return_subscription=emu.add_machine_frame_notifier(function()
    guard(function()
        -- screen:pixels() returns the picture of the period before the one that just ended.
        if (returns>0 and frame-return_frame<=pixels_after and (frame-return_frame)%pixel_step==0) or
            (frame>=pixels_first and frame<=pixels_last) then
            local raw=screen:pixels()
            local out={}
            for i=1,#raw,4 do local b,g,r=raw:byte(i,i+2); out[#out+1]=string.char(r,g,b) end
            write_file(string.format("pixels_%d.bin",frame),table.concat(out))
        end
        -- The director waits for the last score scene in 0x08E94A (attract) or 0x08ECE0 (a game).
        local director=program:read_u32(0x10114c)
        leaving=(director==0x08e94a or director==0x08ece0) and program:read_u8(0x10fd80)==0x82
        local wanted=since_entry<boundaries and frame>=1000 or leaving or (frame+1>=wait_first and frame<=wait_last)
        if wanted then watch_waits() elseif wait_tap then wait_tap:remove(); wait_tap=nil end
        if frame>=display_first and frame<=display_last then dump("display_"..frame) end
        frame=frame+1
        period_start=machine.time:as_double()
        for _,event in ipairs(events) do
            local at=event.at or (event.index<=returns and event.started or nil)
            if not at and event.index and returns>=event.index then event.started=frame+event.after; at=event.started end
            -- Overlapping presses of one button hold it until the last one ends.
            if at and frame==at+event.length then held[event.name]=held[event.name]-1 end
            if at and frame==at then held[event.name]=(held[event.name] or 0)+1 end
            if at and (frame==at or frame==at+event.length) then event.field:set_value(held[event.name]>0 and 1 or 0) end
        end
        for _,poke in ipairs(pokes) do
            if frame==poke.at then program:write_u8(poke.address,poke.value) end
        end
        local r8,r16,r32=function(a) return program:read_u8(a) end,function(a) return program:read_u16(a) end,function(a) return program:read_u32(a) end
        suppress=true
        trace:write(string.format("%d,%02x,%02x,%02x,%04x,%04x,%08x,%08x,%02x,%04x,%02x,%d,%06x,%06x,%02x,%02x\n",frame,r8(0x10fdae),
            r8(0x10fdaf),r8(0x10fd80),r16(0x10fdda),r16(0xd00034),r32(0x10fdb6),r32(0x10fdb0),r8(0x10fdb4),r16(0x10fdac),r8(0x10fec5),
            returns,r32(0x10114c),r32(0x1011f4),r8(0x10c313),r8(0x10008d)))
        trace:flush()       -- a machine that restarts loads this script again: what this copy still held would end up in the other's file
        suppress=false
        if (returns>=stop_returns and frame-return_frame>=stop_after) or frame>=stop_frame then
            trace:close(); calls:close()
            print("RETURN_CAPTURE_DONE")
            machine:exit()
        end
    end)
end)
