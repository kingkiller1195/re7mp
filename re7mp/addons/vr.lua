-- RE7 Multiplayer's VR add-on (re7mp add-on): what a player in REFramework's own VR needs in co-op. Not a script of its own: re7mp.lua loads it with require("re7mp/vr")
-- and hands it what it needs (CFG.api). The launcher's "VR support" box puts it in reframework/autorun/re7mp/vr.lua and takes it out when the box is unticked; "Install / update
-- mod" and the launcher's own update keep it current while it is there. Without a headset it does nothing at all (vrmod:is_hmd_active() is false).
-- re7mp-addon: vr
return function(api)
local CFG, chat_add, enemy, net_send, net_on, peer_present, player_object, pstat, say, state =
    api.CFG, api.chat_add, api.enemy, api.net_send, api.net_on, api.peer_present, api.player_object, api.pstat, api.say, api.state

-- (13.36, 21 Dec, the owner: "make the vr additions a seperate lua like ethans friend that uninstalls and reinstalls when the vr part of the exe is ticked and updates on auto update
-- for any fixes"; "for revive the vr player can hold grip over the other player bleeding out and if they are in vr they can hold hands or 3 seconds to revive").
-- What REFramework's VR (reframework/autorun/re8_vr.lua, the VR script that runs in RE7) does that the mod did not see. Read in its code, NOTHING HERE WAS RUN WITH A HEADSET YET:
--   * MELEE. A swing of the controller (2.2 m/s, or 20 rad/s) asks the held weapon's app.Collision.HitController for its hit (addManualRequest), every frame while the swing lasts,
--     and plays no attack clip. The mod's swing signals (the clip pl0000_MeleeAttack on the small-actions layer, app.Weapon.IsAttacking) stayed quiet, so: a joiner's VR blow on
--     the host's enemy was dropped (its damage needs "a swing of mine" within 1.5 s, HIT.R.ATTACK_WIN_S), the other player heard no swing and saw none. Here: a hook on
--     addManualRequest that counts only calls on the held weapon's own hit controller (re8vr.weapon), one swing per burst of calls. Each swing: HIT.melee_swing (at once, in the
--     hook, so the damage check sees it), the swing sound (CFG.snd.vr_swing, the "w|" event) and the knife swing clip on my stand-in in the other game ("act" and "actb", the
--     two layers a real swing uses).
--   * REVIVE (the owner's design). In VR, hold the grip button with your hand on the player who is down for GRIP_S (3) seconds. When they are in VR too, the two of you can hold
--     hands instead (both grips held, hands within HANDS_M): HANDS_S (1) second. It is the F8 revive underneath (pstat.revive_other with its own hold time, revive_tick,
--     revive_finish): the same distance rule, their bleed-out clock waits while it counts, their game is told the same way. Letting go stops it.
--   * A DOWNED VR PLAYER sends where their hands are, and which grips are held, SEND_S apart (kind 62, "h|lx|ly|lz|rx|ry|rz|grips"); a VR player next to them sees two hand marks
--     there (green while that hand grips) and reaches for them. The hands are Ethan's own hand joints (L_Hand / R_Hand) read right after REFramework has put them on the
--     controllers (re.on_application_entry "PrepareRendering"; its hand pass runs just before PrepareRendering). A hand read further than HEAD_SANE_M from the head is taken as
--     wrong: the grip revive then uses the head (lean over them) and hand holding waits.
local V = {
    on = true, MSG = 62,
    -- melee
    SWING_GAP_S = 0.3,       -- calls with no gap this long are one swing (REFramework asks every frame while the controller moves fast, once per request set)
    CLIP_S = 0.9, CLIP_MAX_S = 1.2, FPS = 30,
    -- (the testers' 20 Dec files, 13.35 and before) a real swing: pl0000_MeleeAttackL = bank 0, motion 2400, weapon set 100, played on layer 1 with mask 120 and, as the second
    -- action, on layer 2 with mask 110, both blend mode 0. The bank scan of the stand-in module (CFG.gmot.clips) is asked first; these numbers are the fallback.
    SWING = { name = "MeleeAttackL", bank = 0, motion = 2400, set = 100, layer = 1, mask = 120, layer2 = 2, mask2 = 110, blend = 0 },
    -- revive
    GRIP_S = 3.0, HANDS_S = 1.0,
    OVER_M = 0.8,            -- the gripping hand within this many metres (across the floor) of the downed player's place ...
    OVER_UP_M = 0.5, OVER_DOWN_M = 2.1, -- ... and between 2.1 m below and 0.5 m above their head (their place is their camera)
    HANDS_M = 0.3, HANDS_TTL = 0.5, SEND_S = 0.12, HEAD_SANE_M = 1.6, MARK_R = 7, MARK_GRIP_R = 10,
    ERRORS_MAX = 20, errors = 0, last_error = nil, off_why = nil,
    hooked = false, hook_tried = false, hook_why = "not tried yet (it goes in when a headset is first on)", hc_addr = nil, hc_at = -100, last_call_at = -100, swing_pending = nil, rep = 0, clip_end_at = nil,
    hands = nil, hands_at = -100, hands_bad = false, joints = nil, joints_key = nil, joints_at = -100,
    their = nil, sent_at = -100, told_down = false, told_me_down = false, buzz_at = -100, was_active = false,
    n = { frames = 0, swings = 0, calls = 0, hook_errors = 0, sounds = 0, clips = 0, clip_by_name = 0, clip_fallback = 0, clip_skipped = 0, ends_sent = 0,
          grip_starts = 0, hands_starts = 0, switched_to_hands = 0, let_go = 0, finished = 0, head_used = 0, bad_hands = 0, hands_sent = 0, hands_heard = 0, bad_msgs = 0 },
    lines = {},
}
CFG.vr = V

function V.note(text)
    local line = tostring(text):sub(1, 220)
    if V.lines[#V.lines] == line then return end
    V.lines[#V.lines + 1] = line
    while #V.lines > 20 do table.remove(V.lines, 1) end
    say("VR: " .. line)
end

-- Is the player in VR with controllers right now? (vrmod is REFramework's; without a headset is_hmd_active() is false and nothing below runs)
function V.active()
    if not V.on or vrmod == nil then return false end
    local ok, a = pcall(function() return vrmod:is_hmd_active() and vrmod:is_using_controllers() end)
    return ok and a == true
end

-- The two grip buttons (left, right)
function V.grips()
    local l, r = false, false
    pcall(function()
        local g = vrmod:get_action_grip()
        l = vrmod:is_action_active(g, vrmod:get_left_joystick()) == true
        r = vrmod:is_action_active(g, vrmod:get_right_joystick()) == true
    end)
    return l, r
end

function V.buzz(seconds, strength, left)
    pcall(function()
        local src = left and vrmod:get_left_joystick() or vrmod:get_right_joystick()
        vrmod:trigger_haptic_vibration(0.0, seconds, 1, strength, src)
    end)
end

local function dist(a, b) return math.sqrt((a.x - b.x) ^ 2 + (a.y - b.y) ^ 2 + (a.z - b.z) ^ 2) end

-- ---------------------------------------------------------------- the hands (read after REFramework placed them)
function V.read_hands()
    if not V.active() then V.hands = nil return end
    local now = os.clock()
    local xf, key = nil, nil
    pcall(function() if re8vr ~= nil and re8vr.transform ~= nil then xf = re8vr.transform end end)
    if xf == nil then
        local go = player_object()
        if go then pcall(function() xf = go:call("get_Transform") end) end
    end
    if xf == nil then V.hands = nil return end
    pcall(function() key = xf:get_address() end)
    if key ~= V.joints_key or not V.joints or now - V.joints_at > 2 then
        V.joints, V.joints_key, V.joints_at = nil, key, now
        pcall(function()
            local l, r = xf:call("getJointByName", "L_Hand"), xf:call("getJointByName", "R_Hand")
            if l and r then V.joints = { l = l, r = r } end
        end)
    end
    local j = V.joints
    if not j then V.hands = nil return end
    local ok = pcall(function()
        local a, b = j.l:call("get_Position"), j.r:call("get_Position")
        V.hands = { l = { x = a.x, y = a.y, z = a.z }, r = { x = b.x, y = b.y, z = b.z } }
        V.hands_at = now
    end)
    if not ok then V.hands, V.joints = nil, nil end
end

-- My hands, or nil when they are old or not believable (further than HEAD_SANE_M from my head)
function V.my_hands(now)
    local h = V.hands
    if not h or now - V.hands_at > 0.5 then return nil end
    local head = state.local_pos
    if head and (dist(h.l, head) > V.HEAD_SANE_M or dist(h.r, head) > V.HEAD_SANE_M) then
        if not V.hands_bad then V.n.bad_hands = V.n.bad_hands + 1 V.note(string.format("the hands read %.1f / %.1f m from the head: not used (the grip revive uses the head)", dist(h.l, head), dist(h.r, head))) end
        V.hands_bad = true
        return nil
    end
    V.hands_bad = false
    return h
end

-- ---------------------------------------------------------------- melee
function V.install_hook()
    if V.hooked then return true end
    local td = sdk.find_type_definition("app.Collision.HitController")
    local m = td and td:get_method("addManualRequest")
    if not m then V.hook_why = "app.Collision.HitController.addManualRequest is not in this game" V.note(V.hook_why) return false end
    sdk.hook(m, function(args)
        if V.hc_addr == nil then return end
        local ok = pcall(function()
            if sdk.to_int64(args[2]) ~= V.hc_addr then return end
            local now = os.clock()
            V.n.calls = V.n.calls + 1
            if now - V.last_call_at > V.SWING_GAP_S then
                V.n.swings = V.n.swings + 1
                V.swing_pending = now
                -- at once: the joiner's damage check reads its copies' health every 0.05 s and wants a swing of mine within 1.5 s of the drop (HIT.R.ATTACK_WIN_S)
                local HIT = enemy and enemy.hit
                if HIT and HIT.melee_swing then pcall(HIT.melee_swing, now) end
            end
            V.last_call_at = now
        end)
        if not ok then V.n.hook_errors = V.n.hook_errors + 1 end
    end, function(retval) return retval end)
    V.hooked, V.hook_why = true, "hooked"
    return true
end

-- The held weapon's hit controller, the only one whose requests are mine (REFramework keeps the held weapon in re8vr.weapon)
function V.refresh_weapon(now)
    if now - V.hc_at < 0.5 then return end
    V.hc_at = now
    local addr = nil
    if V.active() then
        pcall(function()
            local w = re8vr ~= nil and re8vr.weapon or nil
            if w == nil then return end
            local hc = w:call("get_hitController")
            if hc ~= nil then addr = hc:get_address() end
        end)
    end
    V.hc_addr = addr
end

-- The knife swing on my stand-in in the other game: the two layers a real swing plays (V.SWING), ended after the clip's length
function V.swing_clip(now)
    if not peer_present(now) or not pstat.send_event then return end
    local M = CFG.mbank
    -- a clip of my own is being sent (a button swing): that one shows itself
    if M and M.act_sent_key and M.act_sent_key ~= "none" and now - (M.act_sent_at or -100) < 1.0 then V.n.clip_skipped = V.n.clip_skipped + 1 return end
    local S = V.SWING
    local bank, motion, frames = S.bank, S.motion, nil
    local G = CFG.gmot
    local c = G and G.clips and G.clips[S.name]
    if c and c.bank and c.id then
        bank, motion, frames = c.bank, c.id, tonumber(c.frames)
        V.n.clip_by_name = V.n.clip_by_name + 1
    else
        V.n.clip_fallback = V.n.clip_fallback + 1
    end
    V.rep = V.rep % 9 + 1 -- (13.3) a new number restarts the same clip for the next swing
    pstat.send_event("act", string.format("%d_%d_%d_%d_%d.%dx%d", S.layer, bank, motion, S.mask, S.blend, S.set, V.rep))
    pstat.send_event("actb", string.format("%d_%d_%d_%d_%d.%dx%d", S.layer2, bank, motion, S.mask2, S.blend, S.set, V.rep))
    V.clip_end_at = now + math.min(V.CLIP_MAX_S, (frames and frames > 0) and frames / V.FPS or V.CLIP_S)
    V.n.clips = V.n.clips + 1
end

function V.swing_tick(now)
    if V.swing_pending then
        V.swing_pending = nil
        if CFG.snd and CFG.snd.vr_swing then
            local ok, sent = pcall(CFG.snd.vr_swing, now)
            if ok and sent then V.n.sounds = V.n.sounds + 1 end
        end
        pcall(V.swing_clip, now)
    end
    if V.clip_end_at and now >= V.clip_end_at then
        V.clip_end_at = nil
        local M = CFG.mbank
        -- ended only when no clip of my own took the layer over meanwhile (that one ends itself)
        if not (M and M.act_sent_key and M.act_sent_key ~= "none") then pstat.send_event("act", "0_0_0_0_0") end
        if not (M and M.act2_sent_key and M.act2_sent_key ~= "none") then pstat.send_event("actb", "0_0_0_0_0") end
        V.n.ends_sent = V.n.ends_sent + 1
    end
end

-- ---------------------------------------------------------------- revive
-- The players who are down now: { name, pos } (pos = their camera). 3 or 4 players: the team file; two: the other player.
function V.downed(now)
    local list = {}
    if CFG.mp and CFG.mp.lobby4 and CFG.mp.lobby4() then
        for slot, e in pairs(CFG.team.list) do
            if e.down and not e.dead then
                local ok, p = pcall(CFG.mp.pos_of, slot)
                if ok and p then list[#list + 1] = { name = e.name, pos = p } end
            end
        end
    else
        local r = pstat.remote
        local rp = state.remote and state.remote.pos
        if peer_present(now) and r and r.downed and not r.dead and now - (r.at or -100) < 10 and rp then list[1] = { name = state.remote_name, pos = rp } end
    end
    return list
end

function V.over(h, p)
    local dx, dz, dy = h.x - p.x, h.z - p.z, h.y - p.y
    return dx * dx + dz * dz <= V.OVER_M * V.OVER_M and dy <= V.OVER_UP_M and dy >= -V.OVER_DOWN_M
end

-- What my grip is doing now: "hands" (holding a downed VR player's hand), "grip" (on a downed player), or nil
function V.revive_mode(now, gl, gr, list)
    if #list == 0 or not (gl or gr) then return nil end
    local mine = V.my_hands(now)
    local th = V.their
    if mine and th and now - th.at <= V.HANDS_TTL then
        for _, a in ipairs({ gl and mine.l or false, gr and mine.r or false }) do
            if a then
                for _, b in ipairs({ th.gl and th.l or false, th.gr and th.r or false }) do
                    if b and dist(a, b) <= V.HANDS_M then return "hands" end
                end
            end
        end
    end
    local probes = {}
    if mine then
        if gl then probes[#probes + 1] = mine.l end
        if gr then probes[#probes + 1] = mine.r end
    elseif state.local_pos then
        probes[1] = state.local_pos -- the hands cannot be read: lean over them
    end
    for _, h in ipairs(probes) do
        for _, t in ipairs(list) do
            if V.over(h, t.pos) then return "grip", (mine == nil) end
        end
    end
    return nil
end

function V.revive_tick(now)
    local rv = pstat.reviving
    local mine = rv and type(rv.how) == "string" and rv.how:sub(1, 3) == "vr_"
    if pstat.downed or not V.active() or (CFG.busy and CFG.busy.busy) then
        if mine then pcall(pstat.revive_cancel, "VR stopped") end
        return
    end
    local list = V.downed(now)
    if #list == 0 then V.told_down = false
    elseif not V.told_down then
        V.told_down = true
        local their_vr = V.their and now - V.their.at <= 2
        chat_add("VR", string.format("Hold grip with your hand on %s for %.0f s to help them up%s.", tostring(list[1].name or "them"), V.GRIP_S,
            their_vr and string.format(" (they are in VR: hold hands for %.0f s)", V.HANDS_S) or ", or hold hands if they are in VR too"))
    end
    local gl, gr = V.grips()
    local mode, by_head = V.revive_mode(now, gl, gr, list)
    if mode then
        if not rv then
            local hold = mode == "hands" and V.HANDS_S or V.GRIP_S
            local ok, started = pcall(pstat.revive_other, hold, "vr_" .. mode)
            if ok and started then
                if mode == "hands" then V.n.hands_starts = V.n.hands_starts + 1 else V.n.grip_starts = V.n.grip_starts + 1 end
                if by_head then V.n.head_used = V.n.head_used + 1 end
                V.note(string.format("revive started by %s (%.0f s)%s", mode == "hands" and "holding hands" or "the grip", hold, by_head and ", the head was used: the hands could not be read" or ""))
                V.buzz(0.15, 0.6, gl and not gr)
                V.buzz_at = now
            end
        elseif mine then
            if mode == "hands" and rv.how ~= "vr_hands" then
                rv.how = "vr_hands"
                rv.hold = math.min(rv.hold or V.GRIP_S, V.HANDS_S)
                V.n.switched_to_hands = V.n.switched_to_hands + 1
            end
            if now - V.buzz_at >= 0.5 then V.buzz_at = now V.buzz(0.05, 0.3, gl and not gr) end -- a tick in the hand while it counts
        end
    elseif mine then
        V.n.let_go = V.n.let_go + 1
        pcall(pstat.revive_cancel, (gl or gr) and "your hand left them" or "you let go")
    end
end

-- When the F8 revive finishes (re7mp.lua calls this after one of mine): a long buzz
function V.on_revive_done(how)
    if type(how) ~= "string" or how:sub(1, 3) ~= "vr_" then return end
    V.n.finished = V.n.finished + 1
    V.buzz(0.4, 1.0, false)
    V.buzz(0.4, 1.0, true)
end

-- I am down and in VR: my hands go out, SEND_S apart, so a VR player next to me can hold them
function V.send_hands(now)
    if not pstat.downed or (CFG.dw and CFG.dw.dead) then V.told_me_down = false return end
    if not V.active() or not peer_present(now) or now - V.sent_at < V.SEND_S then return end
    if not V.told_me_down then
        V.told_me_down = true
        chat_add("VR", "You are down. If the other player is in VR too, reach out and hold grip: holding hands gets you up.")
    end
    local h = V.my_hands(now)
    if not h then return end
    local gl, gr = V.grips()
    V.sent_at = now
    net_send(V.MSG, string.format("h|%.2f|%.2f|%.2f|%.2f|%.2f|%.2f|%d", h.l.x, h.l.y, h.l.z, h.r.x, h.r.y, h.r.z, (gl and 1 or 0) + (gr and 2 or 0)))
    V.n.hands_sent = V.n.hands_sent + 1
end

net_on(V.MSG, function(payload)
    local a = {}
    for v in tostring(payload):gmatch("[^|]+") do a[#a + 1] = v end
    if a[1] ~= "h" or #a ~= 8 then V.n.bad_msgs = V.n.bad_msgs + 1 return end
    local n = {}
    for i = 2, 7 do
        n[i - 1] = tonumber(a[i])
        if not n[i - 1] then V.n.bad_msgs = V.n.bad_msgs + 1 return end
    end
    local g = math.floor(tonumber(a[8]) or 0)
    V.their = { l = { x = n[1], y = n[2], z = n[3] }, r = { x = n[4], y = n[5], z = n[6] }, gl = g % 2 == 1, gr = g >= 2, at = os.clock() }
    V.n.hands_heard = V.n.hands_heard + 1
end)

-- Two marks where the downed VR player's hands are (green while that hand grips), for a VR player close by
function V.draw(now)
    local th = V.their
    if not th or now - th.at > V.HANDS_TTL or not V.active() then return end
    local head = state.local_pos
    if not head or dist(head, th.r) > 6 then return end
    for _, h in ipairs({ { th.l, th.gl }, { th.r, th.gr } }) do
        local p, g = h[1], h[2]
        pcall(function()
            local sp = draw.world_to_screen(Vector3f.new(p.x, p.y, p.z))
            if sp then draw.filled_circle(sp.x, sp.y, g and V.MARK_GRIP_R or V.MARK_R, g and 0xFF40FF40 or 0xC0FFFFFF, 16) end
        end)
    end
end

-- ---------------------------------------------------------------- every frame
function V.frame()
    if not V.on then return end
    local now = os.clock()
    local act = V.active()
    if act ~= V.was_active then
        V.was_active = act
        V.note(act and "headset and controllers on: VR swings and the VR revive are on" or "headset off: nothing VR runs")
        if not act then V.hands, V.hc_addr = nil, nil end
    end
    if not act then return end
    -- the swing hook goes in the first time a headset is on: a player who ticked the box but plays without one never has it
    if not V.hooked and not V.hook_tried then
        V.hook_tried = true
        local okh, errh = pcall(V.install_hook)
        if not okh then V.hook_why = "the hook failed: " .. tostring(errh):sub(1, 200) V.note(V.hook_why) end
    end
    V.n.frames = V.n.frames + 1
    V.refresh_weapon(now)
    V.swing_tick(now)
    V.revive_tick(now)
    V.send_hands(now)
    V.draw(now)
end

function V.guarded(fn)
    return function()
        if not V.on then return end
        local ok, err = pcall(fn)
        if not ok then
            V.errors = V.errors + 1
            V.last_error = tostring(err):sub(1, 300)
            if V.errors >= V.ERRORS_MAX then
                V.on, V.off_why = false, "switched off after " .. V.errors .. " errors, the last: " .. V.last_error
                V.note(V.off_why)
            end
        end
    end
end

-- For the debug file (re7mp.lua: vr_addon)
function V.report()
    local now = os.clock()
    return {
        about = "13.36: the VR add-on (addons/vr.lua). VR swings counted from REFramework's addManualRequest on the held weapon's hit controller; the revive by grip (3 s) or by holding "
            .. "hands with a downed VR player (1 s); a downed VR player sends its hands (kind 62). Not run with a headset yet.",
        on = V.on, off_why = V.off_why, headset_now = V.active(), hooked = V.hooked, hook_why = V.hook_why, weapon_hit_controller_known = V.hc_addr ~= nil,
        hands_now = V.hands and (now - V.hands_at < 1) and {
            left = string.format("%.2f %.2f %.2f", V.hands.l.x, V.hands.l.y, V.hands.l.z), right = string.format("%.2f %.2f %.2f", V.hands.r.x, V.hands.r.y, V.hands.r.z),
            head = state.local_pos and string.format("%.2f %.2f %.2f", state.local_pos.x, state.local_pos.y, state.local_pos.z) or nil,
            believable = not V.hands_bad } or nil,
        their_hands_age_s = V.their and math.floor((now - V.their.at) * 10) / 10 or nil,
        errors = V.errors, last_error = V.last_error, counts = V.n, lines = V.lines,
        settings = { grip_s = V.GRIP_S, hands_s = V.HANDS_S, over_m = V.OVER_M, hands_m = V.HANDS_M, swing_gap_s = V.SWING_GAP_S },
    }
end

re.on_application_entry("PrepareRendering", V.guarded(V.read_hands))
re.on_frame(V.guarded(V.frame))
end
