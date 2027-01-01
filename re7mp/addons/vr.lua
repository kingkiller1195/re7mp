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
-- (13.55, 23 Dec, the owner: "look into the VR too while you still can") read again against re8_vr.lua and REFramework's public source; STILL NOTHING RUN WITH A HEADSET. New here:
--   * MY REAL HANDS AND HEAD on my body in the other game (kind 65). When in the frame the arms are really on the controllers is measured every session, not believed (V.m, V.at).
--   * THE LEFT HAND UP + left grip: ping, go to them, yes / no to the tape question (V.call). Sticks and headset fly the camera after a death (V.fly, V.cam_offset).
--   * Moves this mod makes of my player go through a moment of black (V.blink).
--   * Three faults of 13.36: a fast hand with a GUN in it played a knife swing on my body in the other game (REFramework asks the hit controller of whatever is held); End of Zoe's fists have
--     their hit controller elsewhere (re8vr.hit_controller) and were never counted; hand joints could be asked during a load.
-- (13.60, 23 Dec, the owner: "look further into the vr") reviewed against re8_vr.lua, REFramework's public source at the installed revision (898a284) and the game's code. STILL NOT RUN WITH A HEADSET:
--   * NOTHING THE MOD DRAWS IS SEEN IN THE HEADSET. The eyes get the game's picture BEFORE REFramework puts its own drawing on it (REFramework::on_frame_d3d12: on_present, which copies the picture
--     to the eyes, runs first, then ImGui). With OpenXR there is no other way in (one projection layer, no panel); with SteamVR all of it is a 25 cm panel at the left hand, shown while looked at.
--     So the chat, "they are down", the tape question, F2's question and the help for the left hand were on the monitor only. Now they are ALSO shown as a subtitle of the game's (V.s), and buzzed.
--   * THE KEYS THAT WERE LEFT: F2 has the left hand's way too (V.call_stuck). F3, F6 and F10 are test tools, F7 (give an item) is the inventory's own Discard.
--   * HEADSET TAKEN OFF: REFramework goes on saying "using controllers" for 30 s (its inactivity timer) while the last places stand still: the arms froze on my body in the other game (V.look_awake).
--   * A gun's direction for the friendly fire test came from the camera: from the muzzle now (V.aim).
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
    hands = nil, hands_at = -100, hands_bad = false, joints = nil, joints_key = nil, joints_at = -100, is_gun = false, moments_on = false,
    their = nil, sent_at = -100, told_down = false, told_me_down = false, buzz_at = -100, was_active = false,
    n = { frames = 0, swings = 0, calls = 0, hook_errors = 0, sounds = 0, clips = 0, clip_by_name = 0, clip_fallback = 0, clip_skipped = 0, ends_sent = 0,
          clip_gun = 0, calls_opened = 0, calls_done = 0, cam_frames = 0, cam_far = 0, blinks = 0, slept = 0, stuck_asked = 0, aimed = 0, blink_seen = 0, blink_none = 0, blink_not_clear = 0,
          grip_starts = 0, hands_starts = 0, switched_to_hands = 0, let_go = 0, finished = 0, head_used = 0, bad_hands = 0, hands_sent = 0, hands_heard = 0, bad_msgs = 0 },
    lines = {},
}
CFG.vr = V

function V.note(text)
    local line = tostring(text):sub(1, 220)
    if V.lines[#V.lines] == line then return end
    V.lines[#V.lines + 1] = line
    while #V.lines > 40 do table.remove(V.lines, 1) end
    say("VR: " .. line)
end

-- Is the player in VR with controllers right now? (vrmod is REFramework's; without a headset is_hmd_active() is false and nothing below runs)
function V.active()
    if not V.on or vrmod == nil or V.asleep then return false end
    local ok, a = pcall(function() return vrmod:is_hmd_active() and vrmod:is_using_controllers() end)
    return ok and a == true
end

-- (13.60) A controller in a hand never gives the same place twice (it is measured anew for every picture). Both of them unchanged to the last digit for STILL_MAX_S = the headset is off, its own menu
-- is open, or they lost their signal: REFramework notices only after its timer (MotionControlsInactivityTimer, 30 s and no less). The first new place wakes everything again.
V.STILL_MAX_S = 2.0
function V.look_awake(now)
    if not V.headset() then V.asleep, V.ctrl_at = false, nil return end
    local same = nil
    pcall(function()
        local c = vrmod:get_controllers()
        local a, b = vrmod:get_position(c[1]), vrmod:get_position(c[2])
        local o = V.ctrl_last
        same = o ~= nil and o[1] == a.x and o[2] == a.y and o[3] == a.z and o[4] == b.x and o[5] == b.y and o[6] == b.z
        V.ctrl_last = { a.x, a.y, a.z, b.x, b.y, b.z }
    end)
    if same ~= true then V.ctrl_at, V.asleep = now, false return end -- (nil: not told, then REFramework's word alone counts)
    if not V.asleep and now - (V.ctrl_at or now) > V.STILL_MAX_S then V.asleep, V.n.slept = true, V.n.slept + 1 end
end

-- The two grip buttons (left, right)
function V.grips()
    local l, r = false, false
    pcall(function()
        local g = vrmod:get_action_grip()
        l = vrmod:is_action_active(g, vrmod:get_left_joystick()) == true
        r = vrmod:is_action_active(g, vrmod:get_right_joystick()) == true
    end)
    if l and V.hand_full(true) then l = false end
    if r and V.hand_full(false) then r = false end
    return l, r
end
-- (13.98, 25 Dec, the owner: "what went on with your review of the vr reloaded mod?") VR RELOADED, IF THE PLAYER HAS IT, uses the same grips: a magazine, a slide or an item held in a hand is held with the grip, and
-- that must not begin a revive or open the left hand's keys here. It says so in globals of its own; they are only READ, nil without it. Not run with that mod or a headset.
V.FULL_L = { "__vr_ammo_in_left_hand", "__vr_left_hand_pose_slide_active", "__vr_grab_hand_pose_lh_active", "__vr_inspect_hand_pose_lh_active" }
V.FULL_R = { "__vr_grab_hand_pose_rh_active", "__vr_inspect_hand_pose_rh_active" }
function V.hand_full(left)
    for _, k in ipairs(left and V.FULL_L or V.FULL_R) do if rawget(_G, k) == true then V.n.hand_full = (V.n.hand_full or 0) + 1 return true end end
    return false
end

function V.buzz(seconds, strength, left)
    pcall(function()
        local src = left and vrmod:get_left_joystick() or vrmod:get_right_joystick()
        vrmod:trigger_haptic_vibration(0.0, seconds, 1, strength, src)
    end)
end

local function dist(a, b) return math.sqrt((a.x - b.x) ^ 2 + (a.y - b.y) ^ 2 + (a.z - b.z) ^ 2) end

-- ---------------------------------------------------------------- the hands (read after REFramework placed them)
-- My player's joints: looked up again when the player changes and every 2 s; nothing is held across a load (13.55: until then a joint of the old level could be asked during one)
function V.rig(now)
    if CFG.busy and CFG.busy.busy then V.joints, V.joints_key = nil, nil return nil end
    local xf, key = nil, nil
    pcall(function() if re8vr ~= nil and re8vr.transform ~= nil then xf = re8vr.transform end end)
    if xf == nil then
        local go = player_object()
        if go then pcall(function() xf = go:call("get_Transform") end) end
    end
    if xf == nil then return nil end
    pcall(function() key = xf:get_address() end)
    if key ~= V.joints_key or not V.joints or now - V.joints_at > 2 then
        local rest = key == V.joints_key and V.joints and V.joints.rest or nil
        V.joints, V.joints_key, V.joints_at = nil, key, now
        pcall(function()
            local l, r = xf:call("getJointByName", "L_Hand"), xf:call("getJointByName", "R_Hand")
            if l and r then V.joints = { l = l, r = r, rest = rest } end
        end)
    end
    return V.joints, xf
end

-- (13.55) WHICH MOMENT OF THE FRAME SHOWS THE REAL HANDS. REFramework puts the arms on the controllers in its own code (update_hand_ik: after UpdateMotion, after LateUpdateBehavior and just before
-- PrepareRendering); the game poses them again every frame. After PrepareRendering should be right by that order, but nobody has seen it with a headset. So it is measured, not believed: REFramework
-- tells where it put each hand (re8vr.last_left_hand_position / last_right_hand_position), and for V.m.FIRST frames at the start, then FRAMES frames every EVERY_S, both hand joints are read at
-- every moment in ORDER and compared with that. The moment with the smallest error is used (the one in use stays while it is within TIE_M of the best); when even that one is BAD_M off, the
-- hands are not sent at all. Every number is in the report (hands_moment).
V.m = { ORDER = { "PrepareRendering", "LockScene", "BeginRendering", "frame", "LateUpdateBehavior" }, best = "PrepareRendering", FIRST = 90, FRAMES = 30, EVERY_S = 10, FAR_S = 2, TIE_M = 0.02, BAD_M = 0.35, MIN_READS = 10,
    win = nil, next_at = -100, windows = 0, changed = 0, by = {}, compare = "not measured yet", low = nil, far = nil, reach = {} }

-- Why the arms are not on the controllers now (REFramework's own answers), nil = they are
function V.hands_why_not()
    if re8vr == nil then return "REFramework's VR script is not there" end
    local why = nil
    pcall(function()
        if re8vr.is_in_cutscene == true then why = "a cutscene, a grab or a scripted camera"
        elseif re8vr.can_use_hands == false then why = "REFramework leaves the arms to the game now"
        elseif re8vr.has_vehicle == true then why = "in a vehicle" end
    end)
    return why
end

function V.at(name)
    local W = V.m
    if not V.active() then if name == W.best then V.hands = nil end return end
    if name ~= W.best and not W.win then return end
    local now = os.clock()
    local j, xf = V.rig(now)
    if not j then V.hands = nil return end
    local l, r
    local ok = pcall(function()
        local a, b = j.l:call("get_Position"), j.r:call("get_Position")
        l, r = { x = a.x, y = a.y, z = a.z }, { x = b.x, y = b.y, z = b.z }
    end)
    if not ok then V.hands, V.joints = nil, nil return end
    if W.win then V.measure(name, l, r) end
    if name == W.best then
        V.hands, V.hands_at = { l = l, r = r }, now
        V.capture(now, j, xf)
    end
end

function V.measure(name, l, r)
    local tl, tr
    pcall(function()
        local a, b = re8vr.last_left_hand_position, re8vr.last_right_hand_position
        if a and b and (a.x ~= 0 or a.y ~= 0 or a.z ~= 0) and (b.x ~= 0 or b.y ~= 0 or b.z ~= 0) then tl, tr = { x = a.x, y = a.y, z = a.z }, { x = b.x, y = b.y, z = b.z } end
    end)
    if not tl then return end
    local d = (dist(l, tl) + dist(r, tr)) / 2
    if d ~= d or d > 1000 then return end
    local e = V.m.win.by[name] or { n = 0, sum = 0, worst = 0 }
    V.m.win.by[name] = e
    e.n, e.sum, e.worst = e.n + 1, e.sum + d, math.max(e.worst, d)
end

-- Once a frame: opens and closes the measuring windows
function V.moments(now)
    local W = V.m
    if V.x and V.x.wall and (V.x.wall.l or V.x.wall.r) then W.win, W.next_at = nil, math.max(W.next_at or 0, now + 1) return end -- (13.195: a hand held back by a wall is not where its controller is)
    if W.win then
        if V.hands_why_not() then W.win, W.next_at = nil, now + 1 return end
        W.win.frames = W.win.frames + 1
        if W.win.frames >= W.win.want then V.close_window(now) end
    elseif now >= W.next_at and not V.hands_why_not() then
        W.win = { frames = 0, want = W.windows == 0 and W.FIRST or W.FRAMES, by = {} }
    end
end

function V.close_window(now)
    local W = V.m
    local by, low = W.win.by, nil
    W.win, W.next_at, W.windows = nil, now + W.EVERY_S, W.windows + 1
    for _, nm in ipairs(W.ORDER) do
        local e = by[nm]
        if e and e.n >= W.MIN_READS then
            e.avg = e.sum / e.n
            local t = W.by[nm] or { windows = 0, worst = 0 }
            W.by[nm] = t
            t.avg, t.worst, t.windows = e.avg, math.max(t.worst, e.worst), t.windows + 1
            if low == nil or e.avg < low then low = e.avg end
        end
    end
    -- a second opinion that does not ask REFramework's arm code: how far the right controller is from the headset, and the right hand joint from the camera (the same but for a hand's length)
    pcall(function()
        local c, h, cam = vrmod:get_position(vrmod:get_controllers()[2]), vrmod:get_position(0), state.local_pos
        if c and h and cam and V.hands then W.reach = { controller_from_headset_cm = math.floor(dist(c, h) * 100), hand_from_camera_cm = math.floor(dist(V.hands.r, cam) * 100) } end
    end)
    if low == nil then
        if W.compare ~= "unchecked" then W.compare = "unchecked" V.note("REFramework told no hand places to compare with: the hands are read after " .. W.best .. ", unchecked") end
        return
    end
    W.compare, W.low = "checked", low
    local cur = by[W.best]
    if not (cur and cur.avg and cur.avg <= low + W.TIE_M) then
        for _, nm in ipairs(W.ORDER) do
            if by[nm] and by[nm].avg and by[nm].avg <= low + W.TIE_M then
                V.note(string.format("the hands are read at %s from now on: %.1f cm from the controllers' places there (%s: %s)", nm, by[nm].avg * 100, W.best, cur and cur.avg and string.format("%.1f cm", cur.avg * 100) or "no reads"))
                W.best, W.changed = nm, W.changed + 1
                break
            end
        end
    elseif W.windows == 1 then
        V.note(string.format("the hands are read at %s: %.1f cm from the controllers' places", W.best, cur.avg * 100))
    end
    local far = low > W.BAD_M and low or nil
    if (far ~= nil) ~= (W.far ~= nil) then V.note(far and string.format("the hand joints are %.0f cm from the controllers at every moment: the hands are not sent", far * 100) or "the hand joints are on the controllers again") end
    W.far = far
    if far then W.next_at = now + W.FAR_S end -- (an arm stretched further than Ethan's looks the same for a moment: asked again soon)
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

-- ---------------------------------------------------------------- my hands on my body in the other game (13.55; kind 65; packing, sending and the receiving side: CFG.vrhands in re7mp.lua)
V.p = { EVERY_S = 1 / 15, SLOW_S = 0.1, STILL_S = 0.2, NECK = 0.4, HEAD_MAX = 80, REST_MAX = 90,
    at = -100, sent_at = -100, seq = 0, last = nil, on = false, why = "nothing sent yet", whys = {}, head_n = 0, head_out = 0, head_why = nil, apart_n = 0, apart_sum = 0, apart_max = 0 }

function V.stop_hands(why)
    local P = V.p
    if P.why ~= why then P.why = why P.whys[why] = (P.whys[why] or 0) + 1 end
    if not P.on then return end
    P.on = false
    if CFG.vrhands and CFG.vrhands.send then pcall(CFG.vrhands.send, "0") end -- (lost on the way? The other game lets go by itself after half a second)
end

function V.pose_why_not(now)
    if not peer_present(now) then return "the other player is not here" end
    if pstat.downed then return "I am down" end
    if CFG.dw and CFG.dw.dead then return "I am dead" end
    local J = CFG.jack
    if J and J.s and J.s.path ~= nil then return "a scripted move of mine" end
    if V.m.far then return "the hand joints are not on the controllers" end
    return V.hands_why_not()
end

-- q as a turn about its own axis: k of it, at most max degrees
function V.part_of(q, k, max)
    local s = q.w < 0 and -1 or 1
    local half = math.acos(math.min(1, q.w * s))
    if half < 1e-3 then return { x = 0, y = 0, z = 0, w = 1 } end
    local h = math.min(half, math.rad(max) / 2) * k
    local f = math.sin(h) / math.sin(half) * s
    return { x = q.x * f, y = q.y * f, z = q.z * f, w = math.cos(h) }
end

-- How the neck and head stand in the body's rest pose, as seen from the player object (each joint's base rotation, up to the top); false when the game will not say
function V.rest_pose(j, VH)
    local function chain(jt)
        local acc, n = nil, 0
        while jt ~= nil and n < 40 do
            local b = VH.read(jt, "get_BaseLocalRotation")
            if not b then return nil end
            acc, n = acc and VH.mul(b, acc) or b, n + 1
            jt = jt:call("get_Parent")
        end
        return acc
    end
    local function name_of_parent(jt) local p = jt:call("get_Parent") return p, p and tostring(p:call("get_Name")) end
    local r = { neck = chain(j.all[2]), head = chain(j.all[3]) }
    if not (r.neck and r.head) then return false, "no rest pose from the game" end
    local _, hp = name_of_parent(j.all[3])
    if hp ~= "Neck" then return false, "the head hangs on " .. tostring(hp) .. ", not on Neck" end
    local np, nn = name_of_parent(j.all[2])
    if nn ~= "Chest" then r.under_neck = np end
    return r
end

-- THE HEAD. REFramework poses the arms and leaves the head joint to the game's animation (it even puts it back after its arm pass), so the joint says nothing about the headset. The camera does: its
-- Transform carries the headset's turn. The rest pose is turned the way the camera looks (a camera looks along -Z, a body faces +Z: half a turn between them), NECK of it in the neck, the rest in the
-- head, at most HEAD_MAX degrees. The check that the rest pose means what I think: at an idle, the animation's own head is near it; more than REST_MAX off and the head is left out.
function V.look(j, root, chest, VH)
    if j.rest == nil then
        local ok, r, why = pcall(V.rest_pose, j, VH)
        j.rest = ok and r or false
        if not j.rest then V.p.head_why = ok and why or tostring(r):sub(1, 120) V.note("the head is not sent: " .. tostring(V.p.head_why)) end
    end
    if not j.rest then return nil end
    local cam = sdk.get_primary_camera():call("get_GameObject"):call("get_Transform")
    local c = VH.read(cam, "get_Rotation")
    if not c then return nil end
    local L = VH.mul(c, { x = 0, y = 1, z = 0, w = 0 })
    local apart = math.abs(math.deg(math.atan(math.sin(VH.yaw_of(L) - VH.yaw_of(root)), math.cos(VH.yaw_of(L) - VH.yaw_of(root)))))
    local P = V.p
    P.apart_n, P.apart_sum, P.apart_max = P.apart_n + 1, P.apart_sum + apart, math.max(P.apart_max, apart)
    local anim = VH.read(j.all[3], "get_Rotation")
    P.rest_off = anim and VH.angle(VH.mul(VH.inv(root), anim), j.rest.head) or nil
    if P.rest_off and P.rest_off > P.REST_MAX then P.head_out = P.head_out + 1 return nil end
    local D = VH.mul(L, VH.inv(root))
    local all = V.part_of(D, 1, P.HEAD_MAX)
    local neck = VH.mul(V.part_of(all, P.NECK, 180), VH.mul(root, j.rest.neck))
    local head = VH.mul(all, VH.mul(root, j.rest.head))
    local under = j.rest.under_neck and VH.read(j.rest.under_neck, "get_Rotation") or chest
    P.head_n = P.head_n + 1
    return VH.mul(VH.inv(under), neck), VH.mul(VH.inv(neck), head)
end

-- The turns to send, in CFG.vrhands.NAMES' order; my player object's turn; whether the head is in it. Or nil and why.
function V.read_pose(j, xf, VH)
    if j.all == nil then
        local all = {}
        for i, nm in ipairs(VH.NAMES) do
            local ok, jt = pcall(function() return xf:call("getJointByName", nm) end)
            if not ok or jt == nil then j.all, j.missing = false, nm break end
            all[i] = jt
        end
        if j.all == nil then j.all = all end
    end
    if not j.all then return nil, "my body has no joint " .. tostring(j.missing) end
    local root, chest = VH.read(xf, "get_Rotation"), VH.read(j.all[1], "get_Rotation")
    if not (root and chest) then return nil, "the game gave no turns" end
    local list = { VH.mul(VH.inv(root), chest) }
    for i = 2, #VH.NAMES do
        list[i] = VH.read(j.all[i], "get_LocalRotation")
        if not list[i] then return nil, "the game gave no turn for " .. VH.NAMES[i] end
    end
    local ok, neck, head = pcall(V.look, j, root, chest, VH)
    if ok and neck and head then list[2], list[3] = neck, head else head = nil end
    return list, root, head ~= nil
end

-- Called at the chosen moment of every frame; sends about 15 a second, fewer when nothing moves
function V.capture(now, j, xf)
    local VH, P = CFG.vrhands, V.p
    if not (VH and VH.pack and VH.send) then P.why = "this re7mp.lua is older than the add-on" return end
    if now - P.at < ((CFG.disk and CFG.disk.slow and CFG.disk.slow(now)) and P.SLOW_S or P.EVERY_S) then return end
    P.at = now
    local why = V.pose_why_not(now)
    if why then return V.stop_hands(why) end
    local list, root, head = V.read_pose(j, xf, VH)
    if not list then return V.stop_hands(root) end
    local text = VH.pack(P.seq + 1, head, VH.yaw_of(root), list)
    if not text then return V.stop_hands("a turn could not be packed") end
    if text:sub(4) == P.last and now - P.sent_at < P.STILL_S then return end -- (4 = after the version and the running number)
    if not P.on then V.note("my hands" .. (head and " and head" or "") .. " are shown to the other player") end
    P.seq, P.last, P.sent_at, P.on, P.why = (P.seq + 1) % 4096, text:sub(4), now, true, nil
    VH.send(text)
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
    local addr, gun = nil, false
    if V.active() and not (CFG.busy and CFG.busy.busy) then -- (13.60: nor during a load, when the weapon may be going down with the level)
        pcall(function()
            local w = re8vr ~= nil and re8vr.weapon or nil
            if w == nil then return end
            local fists = false
            pcall(function()
                local td = w:get_type_definition()
                gun, fists = td:is_a("app.WeaponGun") == true, td:is_a("app.CH9WeaponMelee") == true
            end)
            local hc = nil
            if fists then hc = re8vr.hit_controller else hc = w:call("get_hitController") end -- (13.55) End of Zoe: as re8_vr.lua's melee_attack does
            if hc ~= nil then addr = hc:get_address() end
        end)
    end
    V.hc_addr, V.is_gun = addr, gun
    if gun and addr then V.gun_has_hc = true end -- (for the report: do guns have a hit controller at all?)
end

-- (13.60) Where my gun really points: REFramework's muzzle place and direction (the ones it gives the shot, re8_vr.lua on_pre_shoot). nil = no gun held on a controller: the camera, as without a headset
function V.aim()
    if not V.active() or not V.is_gun or V.hands_why_not() then return nil end
    local p, d = nil, nil
    pcall(function()
        local a, b = re8vr.last_muzzle_pos, re8vr.last_muzzle_forward
        local l = math.sqrt(b.x * b.x + b.y * b.y + b.z * b.z)
        if l > 0.5 and l < 2 then p, d = { x = a.x, y = a.y, z = a.z }, { b.x / l, b.y / l, b.z / l } end
    end)
    local head = state.local_pos
    if not p or (head and not (dist(p, head) < 2.5)) then return nil end
    V.n.aimed = V.n.aimed + 1
    return p, d
end

-- The knife swing on my stand-in in the other game: the two layers a real swing plays (V.SWING), ended after the clip's length
function V.swing_clip(now)
    if not peer_present(now) or not pstat.send_event then return end
    if V.is_gun then V.n.clip_gun = V.n.clip_gun + 1 return end -- (13.55) aiming quickly is no knife swing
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

-- ---------------------------------------------------------------- the VR player's own side (13.55): the keys, spectating, forced moves
-- THE KEYS, WITH THE LEFT HAND. Which buttons are free, read in re8_vr.lua (update_pad_device): the right grip aims, the right trigger shoots, A / B, both stick clicks, the weapon dial and the map are
-- the game's; the left grip only steadies a gun (when that hand is at the gun) and the left trigger turns pages in the inventory and, with OpenXR, makes the left stick the weapon cross while it is held
-- (13.60: OpenXR.hpp binds it to weapondial_start as well; so leave the stick alone meanwhile). Guarding wants both hands up in front, the healing item the right
-- hand behind the back. So: the LEFT hand over the head with the left GRIP held asks for the mod, and nothing in the game moves with it. Then the left TRIGGER: a short pull = what F9 does (they see
-- where I am, I see where they are); held GO_S = go to them (F4); watching after a death = the camera to them (G); with the question "join the tape?" on screen a short pull = yes, held = no.
-- (13.60) THE LEFT STICK PRESSED IN and held STUCK_S, hand up as before = F2, "both stuck: back to the last checkpoint": asks, agrees to their question, or takes mine back, as the key does.
-- (Reviving is the grip on them, above; a healing item next to them works with REFramework's own gesture. Typing a chat message still needs the keyboard.)
V.call = { UP_M = 0.10, UP_S = 0.35, GO_S = 2.0, STUCK_S = 3.0, inputs = {}, stuck_since = nil, stuck_done = false, since = nil, open = false, trig = nil, used = false, wait = false, told = false }

function V.headset()
    if not V.on or vrmod == nil then return false end
    local ok, a = pcall(function() return vrmod:is_hmd_active() end)
    return ok and a == true
end

function V.hand_is_up()
    local up = nil
    pcall(function() -- the controller and the headset themselves: true whatever my Ethan does (dead, in a cutscene)
        local c, h = vrmod:get_position(vrmod:get_controllers()[1]), vrmod:get_position(0)
        if c and h and c.y and h.y then up = c.y - h.y > V.call.UP_M end
    end)
    return up == true
end

function V.question()
    local T = CFG.tapejoin
    local I = T and T.incoming
    if I and I.accepted == nil then
        local ok, quiet = pcall(T.quiet)
        if ok and quiet then return T end
    end
    return nil
end

-- (13.161, 31 Dec, the owner's list: "make A yes and B no") the right hand's A and B, for CFG.ask in re7mp.lua. First answer: is a headset on at all
function V.ab()
    if not V.headset() then return false end
    local a, b = false, false
    pcall(function()
        local r = vrmod:get_right_joystick()
        a, b = vrmod:is_action_active(vrmod:get_action_a_button(), r) == true, vrmod:is_action_active(vrmod:get_action_b_button(), r) == true
    end)
    return true, a, b
end
-- Every question the mod draws at the top of the screen (CFG.tapejoin.mid_text), once, as a subtitle: the drawing itself is never seen in a headset
V.ask = { AGAIN_S = 60 }
function V.asked(text)
    if not V.headset() or not text:find("= yes", 1, true) then return end
    local now, key = os.clock(), text:gsub("%d+", "")
    local Q = V.ask
    if Q.key == key and now - Q.seen < 3 then Q.seen = now return end
    local again = Q.key == key and now - Q.at < Q.AGAIN_S
    Q.key, Q.seen = key, now
    if again then return end
    Q.at = now
    V.tell((text:gsub("%s*%(%d+ s%)", ""):gsub("Y or hold A", "Hold A"):gsub("N or hold B", "hold B"):gsub("= yes%s+hold B", "= yes, hold B"):gsub("%s+", " ")))
    V.signal(2, now)
end
-- (13.161, the owner's list: "The health bars dont show in vr", "Boss health bars dont show") THE BOSS'S HEALTH IN WORDS. A bar can not be drawn into a headset from here (see V.s), so his health is said as a subtitle: when
-- the fight begins, then at each step of STEP, GAP_S apart at least, and never while other words wait. The small bars over ordinary enemies have no such way: they stay on the monitor. NOT RUN with a headset.
V.boss = { STEP = 10, GAP_S = 6, told = {}, at = -100 }
function V.boss_words(rows, now)
    local B = V.boss
    if #rows == 0 or not V.headset() then if #rows == 0 and now - (B.seen or now) > 10 then B.told = {} end return end
    B.seen = now
    if now - B.at < B.GAP_S or V.s.cur or #V.s.q > 0 then return end
    for _, r in ipairs(rows) do
        if r.max and r.max > 0 then
            local pc = math.max(0, math.min(100, math.ceil(r.hp / r.max * 100)))
            local step = math.ceil(pc / B.STEP)
            local last = B.told[r.name]
            if last == nil or math.abs(step - last) >= 1 then
                B.told[r.name], B.at = step, now
                local name = CFG.ids and CFG.ids.label and CFG.ids.label(r.name) or tostring(r.name)
                V.n.boss_words = (V.n.boss_words or 0) + 1
                V.tell(string.format("%s  [%s%s]  %d%%", name, string.rep("|", step), string.rep(".", math.floor(100 / B.STEP) - step), pc), 4) -- (13.163: old news after 4 s)
                return
            end
        end
    end
end

-- (13.164, 31 Dec, the owner: "the teleport doesnt work and the show other player function doesnt work", "the options menu doesnt show and work in vr so it should be an a or b") PROVEN by the 04:12 report: the hand's menu was
-- opened 8 times and not one pull of the left trigger came (calls_opened 8, calls_done 0; F9's finder "Not used yet"; F4 from the keyboard worked). Why the trigger does not come with the grip held is not known. Now the right
-- hand's A and B: A = go to them, B = where are they. The trigger still counts where it comes. Meanwhile the two buttons are kept from the game (V.keep_buttons).
function V.asking() -- a question of the mod's stands: A and B belong to it (CFG.ask)
    local J, T, F, C, U = CFG.tapejoin, CFG.tvask, CFG.vsync, CFG.cutskip, CFG.stuck
    return V.question() ~= nil or CFG.leave ~= nil and CFG.leave.q ~= nil and CFG.leave.q.vis == true or T ~= nil and T.q ~= nil and T.q.answer == nil or F ~= nil and F.mine ~= nil and F.mine ~= false and not F.my_vote or C ~= nil and C.ask == true and not C.my_vote or U ~= nil and U.theirs ~= nil
end
function V.call_words()
    local who = tostring(state.remote_name or "the other player")
    if V.asking() then return "Hold A: yes. Hold B: no" end
    if CFG.dw and CFG.dw.dead then return "A: the camera goes to " .. who end
    return "A: go to " .. who .. ". B: where is " .. who .. "? Left stick in: last checkpoint"
end
function V.call_do(go, now)
    local what
    if CFG.dw and CFG.dw.dead then if not go then return end what = "the camera went to them" pcall(CFG.dw.go_to_friend)
    elseif go then
        what = "go to them (F4)"
        if CFG.tp and CFG.tp.go then
            local ok, text = pcall(CFG.tp.go, now, "VR")
            text = ok and (type(text) == "string" and text or CFG.tp.last_text) or nil
            if text then V.tell((tostring(text):gsub("%s*%(you were at.*$", "")), 5, true) end -- (also why not)
        end
    else
        what = "where are they (F9)"
        if api.pings and api.pings.by_mode and state.remote then pcall(api.pings.by_mode, 3) V.find_at = -100
        else V.tell("Nothing is known of the other player", 4, true) end
    end
    V.n.calls_done = V.n.calls_done + 1
    V.note("left hand up: " .. what)
    V.buzz(0.2, 0.8, true)
end
function V.trigger_do(long, now) -- the trigger as it was: short = yes / where they are, held = no / go to them
    local T = V.question()
    if T then pcall(T.answer, not long, now) V.n.calls_done = V.n.calls_done + 1 V.buzz(0.2, 0.8, true)
    elseif not V.asking() then if CFG.dw and CFG.dw.dead then long = not long end V.call_do(long, now) end -- (dead: the short pull is the camera to them, as before)
end
-- where they are, said again every FIND_S while the finder runs (its marker is drawn, and nothing drawn is seen in a headset). From where I look now.
V.FIND_S = 3
function V.find_tick(now)
    local F = api.pings and api.pings.finder
    if not (F and F.active and F.active(now)) or now - (V.find_at or -100) < V.FIND_S then return end
    V.find_at = now
    local ok, w = pcall(F.where)
    if ok and w then V.n.found_said = (V.n.found_said or 0) + 1 V.tell(tostring(state.remote_name or "The other player") .. ": " .. w.text, 2.5, true) end
end
-- A and B are the game's own buttons too (use, stay at the table ...): while the hand's menu is open they do not reach it. After REFramework's own hook on the same method, which puts them there.
function V.keep_buttons()
    if V.pad_hook ~= nil then return end
    V.pad_hook = false
    local t, b = sdk.find_type_definition("app.Pad"), sdk.find_type_definition("via.hid.GamePadButton")
    local m = t and t:get_method("update")
    if not (m and b) then return end
    local mask = 0
    for _, n in ipairs({ "Decide", "RDown", "RLeft" }) do local f = b:get_field(n) mask = mask | (f and tonumber(f:get_data(nil)) or 0) end
    V.pad_bits = {} -- (13.189) the weapon cross, reload (RLeft) and aim (LTrigBottom), for X.push
    for _, n in ipairs({ "LUp", "LDown", "LLeft", "LRight", "RLeft", "LTrigBottom" }) do local f = b:get_field(n) V.pad_bits[n] = f and tonumber(f:get_data(nil)) or nil end
    for _, n in ipairs({ "RTrigTop", "Decide", "RDown", "RStickPush", "RRight" }) do local f = b:get_field(n) V.pad_bits[n] = f and tonumber(f:get_data(nil)) or nil end -- (13.193) the heal button, and "use" as REFramework presses it for A
    if V.pad_bits.Decide and V.pad_bits.RDown then V.pad_bits.Use = V.pad_bits.Decide | V.pad_bits.RDown end
    sdk.hook(m, function(args)
        local X = V.x
        local item = X and X.hold and X.hold.what == "item" -- (an item in the left hand: A and B belong to it)
        if not V.call.open and not item and not (X and X.press) then return end
        pcall(function()
            local d = sdk.to_managed_object(args[2]):get_field("Device")
            if X then X.pad(args, d) end
            if not V.call.open and not item then return end
            for _, w in ipairs({ "Button", "ButtonDown" }) do d:call("set_" .. w, (tonumber(d:call("get_" .. w)) or 0) & ~mask) end
        end)
    end, function(r) return r end)
    V.pad_hook = true
end

function V.call_stuck(now)
    local C, T, down = V.call, CFG.stuck, false
    if not (T and T.press) then return end
    pcall(function() down = vrmod:is_action_active(vrmod:get_action_joystick_click(), vrmod:get_left_joystick()) == true end)
    if not down then C.stuck_since, C.stuck_done = nil, false return end
    if C.stuck_done then return end
    if not C.stuck_since then
        C.stuck_since = now
        V.tell(T.theirs and "Keep holding the stick in: yes, both games go back to the last checkpoint" or T.mine and "Keep holding the stick in to take your question back"
            or "Stuck? Keep holding the stick in to ask for the last checkpoint (both games)")
    end
    if now - C.stuck_since < C.STUCK_S then return end
    C.stuck_done = true
    if not peer_present(now) then V.tell("The other player is not here: load a save from the pause menu instead.") return end
    V.n.stuck_asked = V.n.stuck_asked + 1
    V.note("left hand up, stick held: F2")
    pcall(T.press, now)
    V.buzz(0.4, 1.0, true)
end

function V.call_tick(now)
    local C = V.call
    if not C.told and peer_present(now) then
        C.told = true
        chat_add("VR", "Left hand over your head, hold left grip: then right hand A = go to them, B = where are they. Grip on a downed player = help them up.")
    end
    local T = V.question()
    if T and C.asked ~= T.incoming then
        C.asked = T.incoming
        -- (13.161: the question itself is said by V.asked, with A and B; the left hand's way goes on working)
    end
    local gl = V.grips()
    local menu, busy = CFG.menu and CFG.menu.open, CFG.busy and CFG.busy.busy
    if not gl or busy or (menu and not V.asking()) or not V.hand_is_up() then
        C.since, C.open, C.trig, C.used, C.wait, C.stuck_since, C.stuck_done, C.clear = nil, false, nil, false, false, nil, false, nil
        return
    end
    C.since = C.since or now
    local t = false
    pcall(function() t = vrmod:is_action_active(vrmod:get_action_trigger(), vrmod:get_left_joystick()) == true end)
    if not C.open then
        if now - C.since < C.UP_S then return end
        C.open, C.wait = true, t -- (a trigger already pulled when the hand went up is not an answer)
        V.n.calls_opened = V.n.calls_opened + 1
        V.buzz(0.1, 0.5, true)
        pcall(V.keep_buttons)
        V.tell(V.call_words(), 4, true)
    end
    do -- (13.164) A and B, each press once, let go first
        local _, a, b = V.ab()
        if a then C.inputs.a = (C.inputs.a or 0) + 1 end
        if b then C.inputs.b = (C.inputs.b or 0) + 1 end
        if t then C.inputs.trigger = (C.inputs.trigger or 0) + 1 end -- (how many turns each was seen down with the menu open: for the report)
        if not a and not b then C.clear = true
        elseif C.clear and a ~= b and not V.asking() then C.clear = nil V.call_do(a, now) end
    end
    V.call_stuck(now)
    if C.wait then C.wait = t
    elseif t then
        C.trig = C.trig or now
        if not C.used and now - C.trig >= C.GO_S then C.used = true V.trigger_do(true, now) end
    elseif C.trig then
        local short = not C.used
        C.trig, C.used = nil, false
        if short then V.trigger_do(false, now) end
    end
    pcall(function() draw.text("[VR] " .. V.call_words(), 24, 250, 0xFF00D7FF) end)
end

-- (13.60) WORDS IN THE HEADSET (why: the note at the top). The game's own subtitle panel (app.MessageLabelGUI, held by app.MessageSystem) takes any text: startDisp(handle, id, text, speaker) puts it into
-- the panel's via.gui.Text when the text is not null, and the id is used only without one (read in re7.exe). It is asked for one of the panel's SPARE lines (getEmptyMultiSubMessageUI: the kind used
-- when several people talk at once, and only one not in use), so a spoken line's own subtitle is not pushed off; with no spare line the ordinary one is taken while nobody speaks, and if somebody
-- begins to meanwhile the line is theirs (V.sub_end takes only its own text down); neither = the words wait. The game's list of running messages does
-- not know this line, so nothing but V.sub_end takes it down: endedDisp(element), what the game calls itself when a line has faded. Called from the frame like CFG.speech's drawMessage (hundreds of
-- lines a session). NEVER RUN: whether it is readable, and where it sits, the test sheet asks. A session that ends inside a call switches it off for the next one (tracer, "vrtext").
-- (13.163, 31 Dec, the owner: "the vr subtitles dont disappear and they overlap") PROVEN by their running game (13.160): 57 lines shown, 55 taken down, 2 errors, and in the log endedDisp threw (a null) at 03:11:04. A line was
-- forgotten BEFORE it was taken down, so one that threw stood there for good and the next was drawn over it. All of it was also done in the frame callback, beside the game's own drawing (the fault behind 13.160's crash at the
-- title), which is LIKELY why it threw. Now: in the game's own turn; found again by its text in the panel that is there now, not by a handle of before a load; taken down by the game's call and by hand, looked at after it, and
-- tried again until it is gone; no new line while an old one stands. Nor while the game's own people speak: they go first, a line of ours gives way to them. Long texts go one part after the other, not in three rows.
V.s = { on = true, SHOW_S = 6, SHORT_S = 3, WAIT_S = 25, MAX = 6, LEN = 90, ERRORS_MAX = 8, EVERY = 0.1, TRIES = 40, q = {}, cur = nil, left = {}, last = nil, at = -100, n = { asked = 0, shown = 0, ended = 0, no_line = 0, ordinary_line = 0, taken_over = 0, too_late = 0, gone = 0, errors = 0, again = 0, gave_way = 0, waited = 0, stuck = 0 }, last_error = nil }
function V.tell(text, ttl, first) -- first: before all that waits, and what is shown now goes
    local S = V.s
    text = tostring(text):gsub("[<>]", ""):gsub("%s+", " "):gsub("^ ", ""):gsub(" $", "")
    if text == "" or (S.q[#S.q] and S.q[#S.q].whole == text) then return end
    S.n.asked = S.n.asked + 1
    local whole, now, at = text, os.clock(), first and 1 or nil
    if first then for i = #S.q, 1, -1 do if S.q[i].first then table.remove(S.q, i) end end if S.cur then S.cur.at = -100 end end
    for _ = 1, 4 do
        local part = text
        if #text > S.LEN then
            local e = text:sub(1, S.LEN + 1):match("^.*() ") -- (at a blank ...)
            if e and e > 20 then e = e - 1 else e = S.LEN while e > 1 and (text:byte(e + 1) or 0) & 0xC0 == 0x80 do e = e - 1 end end -- (... or at least not through the middle of a letter)
            part = text:sub(1, e)
        end
        text = text:sub(#part + 1):gsub("^ ", "")
        table.insert(S.q, at or #S.q + 1, { text = part, whole = whole, at = now, ttl = ttl, first = first })
        at = at and at + 1
        if text == "" then break end
    end
    while #S.q > S.MAX do table.remove(S.q, first and #S.q or 1) end
end
-- (13.64, seen in a simulated headset, 23 Dec: "Story: not playing c03e04_00 here: my own game started it 3 s ago", one after the other in front of the player) the mod's notes to itself stay on the flat screen
V.s.QUIET = { Story = true, Model = true }
-- every line of the mod's chat (re7mp.lua's chat_add calls this)
function V.heard(who, text)
    if not V.on or not V.s.on or not V.headset() or V.s.QUIET[who] then return end
    V.tell(who == "VR" and text or (tostring(who) .. ": " .. tostring(text)))
end
function V.sub_panel()
    local ms = sdk.get_managed_singleton("app.MessageSystem")
    local list = ms and ms:get_field("GUIGameObjectList")
    if not list then return nil end
    for i = 0, math.min(15, (tonumber(list:call("get_Count")) or 0) - 1) do
        local g = list:call("get_Item", i)
        local label = g and g:get_field("MessageLabelComponent")
        if label then return label end
    end
    return nil
end
function V.sub_lines(label) -- every line of the panel: the element and what it says
    local out = {}
    local list = label:get_field("_Elements")
    for i = 0, math.min(31, (list and tonumber(list:call("get_Count")) or 0) - 1) do
        local e = list:call("get_Item", i)
        local t = e and e:call("get_TextElem")
        if t then
            local ok, m = pcall(t.call, t, "get_Message")
            out[#out + 1] = { e = e, t = t, text = ok and m ~= nil and tostring(m) or "", used = e:call("get_IsUse") == true }
        end
    end
    return out
end
function V.sub_wipe(label, text) -- true: nothing in the panel says it any more
    for _, x in ipairs(V.sub_lines(label)) do
        if x.text == text then
            if x.used then pcall(label.call, label, "endedDisp(app.MessageLabelGUI.Element)", x.e) end
            pcall(function() x.e:call("get_RootPanel"):call("set_Visible", false) end)
            pcall(x.t.call, x.t, "set_Message", "")
            pcall(x.e.call, x.e, "set_IsUse", false)
        end
    end
    for _, x in ipairs(V.sub_lines(label)) do if x.text == text then return false end end
    return true
end
function V.sub_others(label) -- somebody of the game's speaks (a prompt at a door is no speech)
    local h = label:call("getInteractMessageUI")
    local e = h and h:call("get_Elem")
    local prompt = e and e:get_address()
    for _, x in ipairs(V.sub_lines(label)) do
        if x.used and x.text ~= "" and x.e:get_address() ~= prompt and not (V.s.cur and x.text == V.s.cur.text) then return true end
    end
    return false
end
function V.sub_start(text, now)
    local S = V.s
    local label = V.sub_panel()
    local h = label and label:call("getEmptyMultiSubMessageUI")
    local ordinary = false
    if h == nil and label then
        local h2 = label:call("getMessageUI")
        if h2 ~= nil and h2:call("get_Elem"):call("get_IsUse") == false then h, ordinary, S.n.ordinary_line = h2, true, S.n.ordinary_line + 1 end
    end
    if h == nil then return false end
    S.cur = { panel = label:get_address(), at = now, text = text, ordinary = ordinary } -- (known before it is shown: whatever happens in between, it is taken down)
    label:call("startDisp(app.MessageLabelGUI.Handle, System.Guid, System.String, via.GameObject)", h, ValueType.new(sdk.find_type_definition("System.Guid")), text, nil)
    S.cur.up, S.n.shown = true, S.n.shown + 1
    return true
end
function V.sub_work(now, all_off) -- inside the game's own turn
    local S = V.s
    if CFG.busy and CFG.busy.busy then return end -- (nothing of the level's is touched during a load; what waits is said after it)
    if not S.on then S.q = {} end
    while S.q[1] and now - S.q[1].at > (S.q[1].ttl or S.WAIT_S) do table.remove(S.q, 1) S.n.too_late = S.n.too_late + 1 end
    local label = V.sub_panel()
    if not label then return end
    local c = S.cur
    if c then
        local others = V.sub_others(label)
        if not (all_off or not S.on or others or now - c.at >= (#S.q > 0 and S.SHORT_S or S.SHOW_S)) then return end
        S.cur = nil
        S.left[#S.left + 1] = { text = c.text, tries = 0, up = true }
        if others and now - c.at < 2 and not c.again and not all_off then
            S.n.gave_way = S.n.gave_way + 1
            table.insert(S.q, 1, { text = c.text, whole = c.text, at = now, again = true })
        end
    end
    for i = #S.left, 1, -1 do
        local x = S.left[i]
        x.tries = x.tries + 1
        local ok, gone = pcall(V.sub_wipe, label, x.text)
        if ok and gone then table.remove(S.left, i) if x.up then S.n.ended = S.n.ended + 1 end
        elseif x.tries >= S.TRIES then table.remove(S.left, i) S.n.stuck = S.n.stuck + 1
        else S.n.again = S.n.again + 1 if not ok then S.last_error = tostring(gone):sub(1, 200) end end
    end
    if #S.left > 0 or #S.q == 0 or all_off or now < (S.try_at or 0) then return end
    if V.sub_others(label) then S.n.waited = S.n.waited + 1 S.try_at = now + 0.5 return end
    local x = S.q[1]
    if V.sub_start(x.text, now) then
        S.cur.again = x.again
        table.remove(S.q, 1)
    else S.n.no_line, S.try_at = S.n.no_line + 1, now + 0.5 end
end
function V.sub_tick(now, all_off)
    local S, T = V.s, api.tracer
    if not S.cur and #S.q == 0 and #S.left == 0 then return end
    if T and T.vrtext_suspect and S.on then S.on = false V.note("words in the headset are off this time: the last session ended inside that call") end
    if (S.job and now - S.job < 5 or now - S.at < S.EVERY) and not all_off then return end
    S.at, S.job = now, now
    local function work()
        S.job = nil
        local wrote = T and T.crumb_idle and T.crumb_idle("vrtext", "a line of words in the headset")
        local ok, r = pcall(V.sub_work, os.clock(), all_off)
        if wrote then pcall(T.crumb, "clean", "the words' call finished") end
        if ok then return end
        if S.cur and not S.cur.up then S.left[#S.left + 1], S.cur = { text = S.cur.text, tries = 0 }, nil end -- (it threw while it went up: whatever is there of it goes)
        S.n.errors, S.last_error = S.n.errors + 1, tostring(r):sub(1, 200)
        table.remove(S.q, 1)
        if S.n.errors == S.ERRORS_MAX then S.on = false V.note("words in the headset are switched off: " .. S.last_error) end
    end
    local J = CFG.marg and CFG.marg.jobs
    if J then J[#J + 1] = work else work() end
end

-- (13.60) THE HANDS BUZZ when something needs an answer, so it is felt even if no words are seen: 2 short ones in both hands = a question (a tape, F2), 3 = the other player is down, again every
-- DOWN_S while they are.
V.g = { left = 0, at = 0, GAP_S = 0.3, DOWN_S = 8, down_at = nil, theirs = nil, toast = nil }
function V.signal(count, now) V.g.left, V.g.at = count, now end
function V.notice_tick(now)
    local G = V.g
    if G.left > 0 and now >= G.at then
        G.left, G.at = G.left - 1, now + G.GAP_S
        V.buzz(0.15, 0.9, true)
        V.buzz(0.15, 0.9, false)
    end
    local r = pstat.remote
    if peer_present(now) and r and r.downed and not r.dead and not pstat.downed and not pstat.reviving then
        if not G.down_at or now - G.down_at >= G.DOWN_S then G.down_at = now V.signal(3, now) end
    elseif not (r and r.downed) then G.down_at = nil end
    local T = CFG.stuck
    if T and T.theirs ~= G.theirs then
        G.theirs = T.theirs
        if T.theirs then
            V.signal(2, now)
            V.tell(tostring(state.remote_name or "The other player") .. " is stuck and wants the last checkpoint (both games reload). Hold A = yes, hold B = no", 20, true)
        end
    end
    local J = CFG.tapejoin
    local toast = (T and T.toast and now < (T.toast_till or 0) and T.toast) or (J and J.toast and J.toast.text) or nil
    if toast ~= G.toast then G.toast = toast if toast then V.tell(toast) end end
end

-- WATCHING AFTER A DEATH. re7mp.lua's flying camera (CFG.dw) writes only the camera's place, never its turn, so the headset always turned the view. But the place it wrote took the headset's own step
-- out again: leaning did nothing. cam_offset gives that step back: REFramework writes the camera Transform WITH the headset and its joint 0 WITHOUT it, right before, in PlayerCamera.lateUpdate
-- (fix_player_camera). More than CAM_MAX_M between them is something else: then nothing is added, as before. Being DOWNED needs nothing: this mod does not move that camera at all.
V.CAM_MAX_M = 1.0
function V.cam_offset(xf)
    if not V.headset() then return 0, 0, 0 end
    local js = xf:call("get_Joints")
    local p, q = xf:call("get_Position"), js[0]:call("get_Position")
    local x, y, z = p.x - q.x, p.y - q.y, p.z - q.z
    local d = math.sqrt(x * x + y * y + z * z)
    if not (d <= V.CAM_MAX_M) then V.n.cam_far = V.n.cam_far + 1 return 0, 0, 0 end
    V.n.cam_frames = V.n.cam_frames + 1
    if d > (V.cam_step_max or 0) then V.cam_step_max = d end
    return x, y, z
end

-- the sticks fly it: left = where you look, right stick up / down = up / down, left grip = fast (added to the keys, CFG.dw.poll_keys)
function V.fly(K)
    if not V.active() then return end
    local l, r = vrmod:get_left_stick_axis(), vrmod:get_right_stick_axis()
    K.w, K.s = K.w or l.y > 0.4, K.s or l.y < -0.4
    K.d, K.a = K.d or l.x > 0.4, K.a or l.x < -0.4
    K.up, K.down = K.up or r.y > 0.6, K.down or r.y < -0.6
    K.fast = K.fast or (V.grips()) == true
end

-- FORCED MOVES GO THROUGH BLACK. Every move this mod makes of my player goes through CFG.tp.place (F4, a story pull, a shared fall ...). With a headset on, a move of more than MIN_M turns the picture black at
-- once with the game's own fade (app.FadeControl "Fade_In_Out_Black", which the black-screen watchdog CFG.fade already finds: requestForceFadeOut, the call the game's BlackOutManager uses), the
-- move happens in the same frame behind it, REFramework's view is centred again, and BLACK_S later it comes back (requestFadeIn). The move itself never waits for the picture. Only from a clear
-- picture (state 0) and never while loading, so no fade of the game's is touched; asked back every RETRY_S until it is clear, and the watchdog's 25 s stand behind that.
-- UNKNOWN: whether this fade fills the headset or only REFramework's floating picture of the menus (the test sheet asks).
V.b = { MIN_M = 1.5, GAP_S = 2, BLACK_S = 0.15, RETRY_S = 0.5, GIVE_UP = 20, at = nil, comp = nil, last = -100, next_at = nil, tries = 0 }
function V.blink(why)
    local B, F, now = V.b, CFG.fade, os.clock()
    if not V.headset() or B.at or now - B.last < B.GAP_S then return false end
    if not F or F.disabled or (CFG.busy and CFG.busy.busy) then return false end
    if not F.comp then local c, nm = F.find(now) if c then F.comp, F.comp_name = c, nm end end
    if not F.comp then V.n.blink_none = V.n.blink_none + 1 return false end
    if F.read_state() ~= 0 then V.n.blink_not_clear = V.n.blink_not_clear + 1 return false end
    local T = api.tracer
    if T then pcall(T.crumb, "fade", "black for a moment: " .. tostring(why)) end
    local ok, err = pcall(function() F.comp:call("requestForceFadeOut") end)
    if T then pcall(T.crumb, "clean", "fade call finished") end
    if not ok then V.n.blink_none = V.n.blink_none + 1 V.note("the picture could not be made black: " .. tostring(err):sub(1, 100)) return false end
    B.at, B.comp, B.last, B.next_at, B.tries, B.seen = now, F.comp, now, now + B.BLACK_S, 0, false
    V.n.blinks = V.n.blinks + 1
    pcall(function() vrmod:recenter_view() end)
    V.note("black for a moment: " .. tostring(why))
    return true
end

function V.blink_tick(now, at_once)
    local B = V.b
    if not B.at then return end
    if CFG.busy and CFG.busy.busy then B.at, B.comp = nil, nil return end -- (a load took over: its objects go down, and its own fade is the game's business)
    local st = nil
    pcall(function() st = tonumber(B.comp:call("get_FadeState")) end)
    if st and st ~= 0 then B.seen = true end
    if now < B.next_at and not at_once then return end
    if B.tries > 0 and (st == 0 or st == nil or B.tries >= B.GIVE_UP) then -- clear again; or the object went with a load, whose own fade is the game's business
        if B.seen then V.n.blink_seen = V.n.blink_seen + 1 end
        if st ~= 0 then V.note(st == nil and "the fade went away while it was black (a load)" or "the picture would not come back: left to the black-screen watchdog") end
        B.at, B.comp = nil, nil
        return
    end
    B.tries, B.next_at = B.tries + 1, now + B.RETRY_S
    pcall(function() B.comp:call("requestFadeIn") end)
end

function V.before_move(player, x, y, z)
    if not V.headset() then return end
    local p = player:call("get_Transform"):call("get_Position")
    local d = dist(p, { x = x, y = y, z = z })
    if d > V.b.MIN_M then V.blink(string.format("my player was moved %.0f m", d)) end
end

-- ---------------------------------------------------------------- (13.189) CO-OP WITH THE HANDS: name and health in the world, high five, pointing, passing an item, holsters, hand reloading
-- The owner, 1 Jan: "we should just expand on praydogs vr ourselves and add co op features to the vr"; "make sure they are cross platform and can work with another vr player".
-- WHERE IT COMES FROM: REFramework's own VR (MIT licence, praydog: re8_vr.lua, RE8VR.cpp, VR.cpp, read for this) and the game. NOTHING is taken from VR Reloaded; where it is installed the holsters and the
-- reloading here stay off (X.other_mod). REFramework's files are not changed: an update of it changes nothing here.
-- ANY HEADSET: only REFramework's own actions (grip, A, B) and places, which it fills from OpenXR and from SteamVR alike; no button of one brand. ANY PAIR: each game compares MY hands with THEIR body as it
-- stands here (their real hands are on it when they wear a headset too), so host or joiner, headset or flat screen makes no difference. What the other one must see is in re7mp.lua (CFG.vrplay, kind 106).
-- THE GAME DOES THE WORK: a holster presses the game's own weapon cross, a magazine its own reload button. No ammunition is counted here, and both buttons go on working as always.
-- PLACES are measured from the headset, in metres: right, up, forward of where the head looks (flat). The heal gesture of REFramework (right hand BEHIND) and its block (both hands up in front) keep their room.
-- NOT RUN WITH A HEADSET. Report: vr_addon.play.
V.x = { FILE = "re7mp/vr_features.json", ERRORS_MAX = 10,
    set = { tag = true, touch = true, point = true, pass = true, holsters = true, reload = true, throw = true, wrist = true, torch = true, hands_on = true, heal = true, feel = true, duck = true, wall = true, wrist_size = 0.2, fingers = true, finger_flip = false, tag_size = 0.12, tag_up = 0.35 },
    LABELS = { { "tag", "Name and health over the other player" }, { "touch", "High five and fist bump" }, { "point", "Point with the left hand + grip = ping that place" },
        { "pass", "Pass an item: left hand to the chest + grip, let go at the other player" }, { "holsters", "Holsters: right hand to a hip or shoulder + grip" }, { "reload", "Reload by hand: left hip + grip, then to the gun" },
        { "throw", "Throw a magazine or an item: swing the left hand and let go of the grip" },
        { "hands_on", "Use things by hand: grip on items and drawers, push doors and buttons" }, { "heal", "Heal: left hand over the shoulder takes a bottle, tip it over the right arm (off: REFramework's own way)" },
        { "feel", "Feel shots, hits and a low heartbeat" }, { "duck", "Duck for real: Ethan crouches" },
        { "wall", "Hands stop at walls (open hand: palm flat on it), buttons give way" },
        { "wrist", "Look at your left wrist: health, ammunition, the other player" }, { "torch", "The torch is in the left hand (hanging down: on the head)" },
        { "fingers", "Fingers: grip = point, grip + trigger = thumbs up, and a thumb on a button = fist" }, { "finger_flip", "My fingers bend the wrong way (backwards)" } },
    -- { right from, to, up from, to, forward from, to }
    HOLSTERS = { { "right shoulder", "LUp", { 0.08, 0.35, -0.30, 0.02, -0.06, 0.14 } }, { "left shoulder", "LLeft", { -0.36, -0.06, -0.42, -0.10, 0.0, 0.28 } },
        { "right hip", "LRight", { 0.06, 0.38, -0.95, -0.55, -0.08, 0.16 } }, { "left hip", "LDown", { -0.40, -0.06, -0.95, -0.50, -0.05, 0.30 } } },
    BELT = { -0.42, -0.04, -0.95, -0.50, -0.12, 0.32 }, CHEST = { -0.26, 0.14, -0.50, -0.20, 0.04, 0.32 },
    GUN_M = 0.17, PRESS_S = 0.15, NEAR_M = 0.35, BODY_M = 0.65, TOUCH_M = 0.15, FIVE_MS = 1.0, BUMP_MS = 0.35, POINT_S = 0.6, POINT_OUT_M = 0.42, POINT_MAX_M = 25, LABEL_S = 12, AMMO = 10,
    hold = nil, press = nil, was_l = false, was_r = false, err = {}, off = {}, at_hand = {}, log = {},
    n = { tags = 0, tag_failed = 0, fives = 0, bumps = 0, points = 0, points_none = 0, took_item = 0, next_item = 0, gave = 0, not_given = 0, put_back = 0, draws = 0, mags = 0, mags_in = 0, mags_dropped = 0, pressed = 0 } }
local X = V.x
pcall(function()
    local d = json.load_file(X.FILE)
    if type(d) ~= "table" then return end
    for k, v in pairs(X.set) do if type(d[k]) == type(v) then X.set[k] = d[k] end end
end)
function X.note(t)
    X.log[#X.log + 1] = string.format("%.1f %s", os.clock(), t)
    while #X.log > 30 do table.remove(X.log, 1) end
    V.note(t)
end
function X.job(fn) -- inside the game's own turn
    local J = CFG.marg and CFG.marg.jobs
    if not J then return false end
    J[#J + 1] = fn
    return true
end
-- each feature for itself: one that throws goes off alone, the rest of the add-on stays
function X.run(name, fn, ...)
    if X.off[name] then return nil end
    local ok, r = pcall(fn, ...)
    if ok then return r end
    X.err[name] = (X.err[name] or 0) + 1
    X.last_error = name .. ": " .. tostring(r):sub(1, 220)
    if X.err[name] >= X.ERRORS_MAX then X.off[name] = X.last_error X.note("switched off after errors, " .. X.last_error) end
    return nil
end
-- VR Reloaded has holsters and reloading of its own: two at once would fight over the same grips. It is known by its globals' names (V.FULL_L); only looked for, never written.
function X.other_mod(now)
    if X.other or now - (X.other_at or -100) < 5 then return X.other == true end
    X.other_at = now
    for k in pairs(_G) do if type(k) == "string" and k:sub(1, 5) == "__vr_" then X.other = true X.note("VR Reloaded is running: its holsters and reloading are used, mine are off") break end end
    return X.other == true
end
function X.free(now) -- may the hands do something of mine?
    if CFG.busy and CFG.busy.busy then return false end
    if pstat.downed or pstat.reviving or (CFG.dw and CFG.dw.dead) or (CFG.menu and CFG.menu.open) or V.call.open then return false end
    if V.hands_why_not() then return false end
    if now - (X.inv_at or -100) > 0.2 then
        X.inv_at, X.inv = now, false
        pcall(function() X.inv = sdk.get_managed_singleton("app.MenuManager"):call("isOpenInventoryMenu") == true end)
    end
    return not X.inv
end
-- a controller as seen from the headset: { right, up, forward }. The headset's own backward axis is its third column (RE8VR.cpp, update_heal_gesture)
function X.from_head(i)
    local m = vrmod:get_transform(0)
    local b, h, c = m[2], vrmod:get_position(0), vrmod:get_position(vrmod:get_controllers()[i])
    local fx, fz = -b.x, -b.z
    local l = math.sqrt(fx * fx + fz * fz)
    if l > 0.35 then X.fx, X.fz = fx / l, fz / l end -- (looking straight down at the hip: the direction of a moment ago)
    if not X.fx then return nil end
    local dx, dy, dz = c.x - h.x, c.y - h.y, c.z - h.z
    return { -dx * X.fz + dz * X.fx, dy, dx * X.fx + dz * X.fz }
end
function X.inside(p, b) return p ~= nil and p[1] >= b[1] and p[1] <= b[2] and p[2] >= b[3] and p[2] <= b[4] and p[3] >= b[5] and p[3] <= b[6] end

-- ---- the game's own buttons, pressed for the player (V.keep_buttons has the hook: after REFramework's own, which writes the whole pad)
function X.push(button, now)
    V.keep_buttons()
    local bit = V.pad_bits and V.pad_bits[button]
    if V.pad_hook ~= true or not bit then X.note("the game's button " .. button .. " cannot be pressed from here") return false end
    X.press = { bit = bit, till = now + X.PRESS_S }
    return true
end
function X.pad(args, d) -- in that hook
    local p = X.press
    if not p then return end
    if os.clock() > p.till then X.press = nil return end
    local man = sdk.get_managed_singleton("app.PadManager")
    local pad = man and (man:call("get_activePad") or man:call("get_mergedPad"))
    if pad == nil or pad:get_address() ~= sdk.to_int64(args[2]) then return end -- (the same pad REFramework writes)
    for _, w in ipairs({ "Button", "ButtonDown" }) do d:call("set_" .. w, (tonumber(d:call("get_" .. w)) or 0) & ~(V.pad_bits.LTrigBottom or 0) | p.bit) end
    X.n.pressed = X.n.pressed + 1
end

-- ---- holsters: the weapon cross (Up, Left, Right, Down) on the body. What is where is the player's own choice, in the game's inventory.
function X.weapon() local a = nil pcall(function() a = re8vr.weapon and re8vr.weapon:get_address() or nil end) return a end
function X.holsters(now, grip, edge)
    local L = X.learn
    if L and now - L.at > 1.5 then X.at_hand[L.button], X.learn = X.weapon() or false, nil end
    local p, at = X.from_head(2), nil
    for _, h in ipairs(X.HOLSTERS) do if X.inside(p, h[3]) then at = h break end end
    if at ~= X.over then X.over = at if at and not grip then V.buzz(0.04, 0.25, false) end end
    if not at or not edge then return end
    local w = X.weapon()
    if w and X.at_hand[at[2]] == w then return end -- (it is in the hand already: the grip only aims)
    if X.push(at[2], now) then
        X.n.draws, X.learn = X.n.draws + 1, { button = at[2], at = now }
        V.buzz(0.12, 0.8, false)
        X.note("holster: " .. at[1] .. " (" .. at[2] .. ")")
    end
end

-- ---- reloading by hand
function X.gun_kind()
    local name = ""
    pcall(function() name = tostring(re8vr.weapon:call("get_GameObject"):call("get_Name")):lower() end)
    X.gun_name = name
    for _, k in ipairs({ { "shotgun", "shotgun" }, { "magnum", "magnum" }, { "machinegun", "machinegun" }, { "wp1030", "shotgun" }, { "wp1230", "shotgun" }, { "wp1330", "shotgun" }, { "wp1140", "magnum" },
        { "wp1160", "machinegun" }, { "cannon", "flame" }, { "grenade", "flame" }, { "wp1110", "flame" } }) do if name:find(k[1], 1, true) then return k[2] end end
    return "handgun"
end
function X.to_gun(h) -- from my left hand to the gun: the line from the right hand towards the muzzle, its first 60 %
    local a, b = h.r, nil
    pcall(function() local m = re8vr.last_muzzle_pos b = { x = a.x + (m.x - a.x) * 0.6, y = a.y + (m.y - a.y) * 0.6, z = a.z + (m.z - a.z) * 0.6 } end)
    if not b or dist(a, b) > 0.9 then b = a end
    local dx, dy, dz = b.x - a.x, b.y - a.y, b.z - a.z
    local l = dx * dx + dy * dy + dz * dz
    local k = l > 1e-6 and math.max(0, math.min(1, ((h.l.x - a.x) * dx + (h.l.y - a.y) * dy + (h.l.z - a.z) * dz) / l)) or 0
    return dist(h.l, { x = a.x + dx * k, y = a.y + dy * k, z = a.z + dz * k })
end

-- ---- passing an item (the offer, the answer and the 3 m are the mod's own: give.item, as F7)
function X.ammo_kind(low)
    return low:find("shotgun") and "shotgun" or low:find("magnum") and "magnum" or low:find("machine") and "machinegun" or (low:find("flame") or low:find("acid") or low:find("burner")) and "flame" or "handgun"
end
function X.label(id)
    local label = id
    pcall(function() label = CFG.ids and CFG.ids.item_label and CFG.ids.item_label(id) or id:gsub("(%l)(%u)", "%1 %2") end)
    return label
end
function X.items()
    local out, seen, G, I = {}, {}, api.give, api.items
    for _, e in ipairs(api.inventory_items() or {}) do
        local id, low = tostring(e.id), tostring(e.id):lower()
        local cat = I and I.cat_cache and I.cat_cache[e.id]
        local heal = cat == 3 or low:find("herb") or low:find("remedy") or low:find("medicine")
        local ammo = cat == 2 or low:find("bullet") or low:find("ammo")
        if not seen[id] and X.set.heal and low:find("remedy") then -- (13.193) a bottle is for me as well, the last one too; `mine` = not to be given away
            seen[id] = true
            local _, least = G.would_empty_entry(e.id, 1)
            table.insert(out, 1, { id = e.id, n = 1, label = X.label(id), kind = "medicine", remedy = true, mine = not (G.last_ok or type(least) == "number" and least > 1) })
        elseif not seen[id] and (heal or ammo or cat == 7 or low:find("chem") or low:find("gunpowder")) then
            seen[id] = true
            local n = ammo and X.AMMO or 1 -- (kinds: X.ammo_kind)
            local _, least = G.would_empty_entry(e.id, 1)
            if type(least) == "number" and n >= least and not G.last_ok then n = ammo and least - 1 or 0 end -- (the last of a kind stays, unless the player ticked that box: see give.would_empty_entry)
            if type(least) == "number" then n = math.min(n, least) end
            if n >= 1 then
                local label = X.label(id)
                local kind = heal and (low:find("herb") and "herb" or "medicine") or ammo and X.ammo_kind(low) or "medicine"
                table.insert(out, heal and 1 or #out + 1, { id = e.id, n = n, label = label, kind = kind })
            end
        end
    end
    return out
end
function X.say_item()
    local it = X.hold.list[X.hold.i]
    CFG.vrplay.hold(it.kind)
    local give = not it.mine and peer_present(os.clock()) and X.set.pass
    V.tell(string.format("%s x%d.%s%s A: next, B: put it back", it.label, it.n, it.remedy and " Tip it over your right arm to heal." or "", give and " Let go at " .. CFG.vrplay.who() .. " to give it." or ""), 6, true)
end
function X.near_them(h) -- my left hand at one of their hands, or at their body
    local t = X.their_hands()
    if t and math.min(dist(h.l, t.l), dist(h.l, t.r)) < X.NEAR_M then return true end
    local p = state.render_pos or state.remote and state.remote.pos
    if not p then return false end
    local dx, dz, dy = p.x - h.l.x, p.z - h.l.z, h.l.y - p.y
    return dx * dx + dz * dz < X.BODY_M * X.BODY_M and dy > -1.6 and dy < 0.3
end

-- ---- the other player's hands: the joints of the body that stands here (on their controllers while they wear a headset, CFG.vrhands; else the animation's)
function X.their_hands()
    local B = CFG.body
    if not (B and B.go and B.xf) or not peer_present(os.clock()) then return nil end
    local l, r = B.xf:call("getJointByName", "L_Hand"), B.xf:call("getJointByName", "R_Hand")
    if not l or not r then return nil end
    local a, b = l:call("get_Position"), r:call("get_Position")
    return { l = { x = a.x, y = a.y, z = a.z }, r = { x = b.x, y = b.y, z = b.z } }
end
function X.touch(now, h, gl, gr)
    local p, last = state.render_pos or state.remote and state.remote.pos, X.last
    local head = state.local_pos
    if not p or not head or dist(p, head) > 2.2 then X.last = nil return end
    local t = X.their_hands()
    if not t then X.last = nil return end
    X.last = { at = now, h = h, t = t }
    local dt = last and now - last.at or 0
    if dt < 0.001 or dt > 0.15 or X.hold then return end
    for _, m in ipairs({ "l", "r" }) do for _, o in ipairs({ "l", "r" }) do
        local d = dist(h[m], t[o])
        if d < X.TOUCH_M then
            local fist = m == "l" and gl or m == "r" and gr
            -- how fast the two came together (both hands count, so it is the same number in both games)
            local a, b, c, e = h[m], last.h[m], t[o], last.t[o]
            local v = math.sqrt(((a.x - b.x) - (c.x - e.x)) ^ 2 + ((a.y - b.y) - (c.y - e.y)) ^ 2 + ((a.z - b.z) - (c.z - e.z)) ^ 2) / dt
            if v >= (fist and X.BUMP_MS or X.FIVE_MS) and v < 15 then
                if CFG.vrplay.touch(fist and "b" or "f") then X.n[fist and "bumps" or "fives"] = X.n[fist and "bumps" or "fives"] + 1 V.buzz(0.15, 1.0, m == "l") end
                return
            end
        end
    end end
end
function V.touched() V.buzz(0.15, 1.0, true) V.buzz(0.15, 1.0, false) end -- (they saw it first)

-- ---- pointing: from the eyes over the left hand, as one points. The marker and the chat line in the other game are F9's own (kind 2)
function X.point(now, h)
    local o, eye = state.local_pos, CFG.aim and CFG.aim.eye
    if not o or not eye then return end
    local l = dist(o, h.l)
    local d = { x = (h.l.x - o.x) / l, y = (h.l.y - o.y) / l, z = (h.l.z - o.z) / l }
    local function at(s) return { x = o.x + d.x * s, y = o.y + d.y * s, z = o.z + d.z * s } end
    local from, lo, hi = at(l + 0.15), l + 0.15, X.POINT_MAX_M
    if eye.blocked(from, at(hi)) ~= true then X.n.points_none = X.n.points_none + 1 V.buzz(0.05, 0.3, true) return end
    for _ = 1, 9 do local mid = (lo + hi) / 2 if eye.blocked(from, at(mid)) == true then hi = mid else lo = mid end end
    local p = at(lo)
    if now - (api.pings.last_sent or -100) < 1.5 then return end
    api.pings.last_sent = now
    local text = string.format("%.2f;%.2f;%.2f", p.x, p.y, p.z)
    if not CFG.mp.say("p", text) then net_send(2, text) end
    CFG.vrplay.send(string.format("p|%.2f|%.2f|%.2f", p.x, p.y, p.z))
    X.n.points = X.n.points + 1
    V.buzz(0.15, 0.8, true)
    V.pointed(p.x, p.y, p.z, false)
end
function V.pointed(x, y, z, theirs)
    X.spot = { x = x, y = y, z = z, till = os.clock() + X.LABEL_S, text = (theirs and CFG.vrplay.who() .. ": " or "") .. "HERE" }
    local head = state.local_pos
    if theirs and V.headset() and head then V.tell(string.format("%s points at something, %.0f m away", CFG.vrplay.who(), dist(head, X.spot)), 5) end
end

-- ---- (13.190) holding it out: the left hand with a magazine or an item reaches towards the other player. They take it (F / A, or their hand round it: CFG.vrplay); nobody has to let go.
function X.reaching(h)
    local p, o, r, at = state.render_pos or state.remote and state.remote.pos, state.local_pos, pstat.remote, X.from_head(1)
    if not (p and o and at) or r and r.downed or at[2] < -0.6 then return false end
    local hand, me = math.sqrt((p.x - h.l.x) ^ 2 + (p.z - h.l.z) ^ 2), math.sqrt((p.x - o.x) ^ 2 + (p.z - o.z) ^ 2)
    return me < X.OFFER_FAR_M and me - hand > X.OFFER_OUT_M and math.abs(p.y - o.y) < 1.5
end
function X.give_up_mag(H) -- which ammunition of my inventory a magazine stands for; false = none to spare
    if H.spare == nil then
        H.spare = false
        for _, it in ipairs(X.items()) do if it.kind == H.kind then H.spare = it break end end
    end
    return H.spare
end
function X.hand_over(H, it)
    X.hold = nil
    CFG.vrplay.hold(nil)
    if it.mine then V.tell("It is your last one: it stays with you", 4, true) return end -- (13.193)
    if api.give.item(it.id, it.n) then X.n.gave = X.n.gave + 1 V.buzz(0.25, 1.0, true)
    else X.n.not_given = X.n.not_given + 1 V.buzz(0.05, 0.3, true) end -- (why not is said by give.item itself, in the chat and so in the headset)
end
function X.offer(now, h, H) -- true = it was handed over
    local P = CFG.vrplay
    if H.offered and P.taken then X.n.taken = (X.n.taken or 0) + 1 X.hand_over(H, H.offered) return true end
    if not X.set.pass or not peer_present(now) then return false end
    local out = X.reaching(h) and not (H.what == "mag" and X.to_gun(h) < X.GUN_M + 0.1)
    local it = H.what == "item" and H.list[H.i] or nil
    if H.offered and (it and it ~= H.offered or not out and now - H.out_at > 0.5) then H.offered = nil P.hold_out(nil) end -- (another item, or the hand is back)
    if not out then H.since = nil return false end
    H.out_at, H.since = now, H.since or now
    if H.offered or now - H.since < X.OFFER_S then return false end
    it = it or X.give_up_mag(H)
    if it and it.mine then
        if not H.said then H.said = true V.tell("It is your last one: it stays with you", 4, true) end
        return false
    end
    if not it then
        if not H.said then H.said = true V.tell("No ammunition to spare for this gun (the last one stays with you)", 4, true) end
        return false
    end
    H.offered = it
    P.hold_out(it)
    V.buzz(0.08, 0.6, true)
    V.tell(string.format("You hold out %s x%d: %s can take it", it.label, it.n, P.who()), 4, true)
    return false
end
function V.offered(o) if V.headset() then V.tell(string.format("%s holds out %s x%d: close your hand on it", CFG.vrplay.who(), o.label, o.n), 5, true) end end
function X.take(h, l, r) -- a grip closing on the hand that holds something out to me; returns which of my hands did
    local o, t = CFG.vrplay.offer, X.their_hands()
    if not o or not t then X.at_offer = nil return nil end
    local near = dist(h.l, t.l) < X.TAKE_M and "l" or dist(h.r, t.l) < X.TAKE_M and "r" or nil
    if dist(h.r, t.l) < X.TAKE_M and r then near = "r" end
    if near and near ~= X.at_offer then V.buzz(0.04, 0.4, near == "l") end
    X.at_offer = near
    if not near or not (near == "l" and l or near == "r" and r) then return nil end
    if CFG.vrplay.take() then X.n.took = (X.n.took or 0) + 1 V.buzz(0.2, 1.0, near == "l") end
    return near
end
X.OFFER_FAR_M, X.OFFER_OUT_M, X.OFFER_S, X.TAKE_M = 1.8, 0.35, 0.25, 0.24

-- ---- (13.192, the owner: "Wrist and torch are a great idea") THE WRIST: the left hand raised and looked at. My health and the gun (loaded + in the bag), above it the other player. The words are the floating name's (X.tag).
X.WRIST = { SEE = 0.95, KEEP = 0.88, FAR_M = 0.65, LOW_M = -0.45, WAIT_S = 0.25, UP_M = 0.09, LINE_M = 0.035, GUN_S = 0.5 }
function X.count_gun() -- (in the game's turn) how many are loaded: the numbers the game would save for the gun (as the item box reads them, re7mp.lua X.gun_text)
    local n, g = nil, re8vr.weapon:call("getWeaponGunSaveData()")
    for _, b in ipairs(g and CFG.mold.items(g:get_field("BulletInfoList")) or {}) do n = (n or 0) + (tonumber(b:get_field("LoadNum")) or 0) end
    X.loaded = n
end
function X.spare(kind)
    local n = 0
    for _, e in ipairs(api.inventory_items() or {}) do
        local low = tostring(e.id):lower()
        if (low:find("bullet") or low:find("ammo")) and X.ammo_kind(low) == kind then n = n + (tonumber(e.count) or 1) end
    end
    return n
end
function X.wrist(now, h, steady)
    local W, see = X.WRIST, false
    if X.set.wrist and not X.hold and not steady and not CFG.vrplay.offer then
        local b, a, c = vrmod:get_transform(0)[2], vrmod:get_position(0), vrmod:get_position(vrmod:get_controllers()[1])
        local x, y, z = c.x - a.x, c.y - a.y, c.z - a.z
        local l = math.sqrt(x * x + y * y + z * z)
        see = l > 0.1 and l < W.FAR_M and y > W.LOW_M and -(x * b.x + y * b.y + z * b.z) / l > (X.wrist_on and W.KEEP or W.SEE)
    end
    X.wrist_since = see and (X.wrist_since or now) or nil
    local on = see and now - X.wrist_since >= W.WAIT_S
    if on and not X.wrist_on then X.n.wrist = (X.n.wrist or 0) + 1 end
    X.wrist_on = on
    if not on then X.tag.want("wrist") X.tag.want("wrist2") return end
    if now - (X.gun_at or -100) > W.GUN_S then
        X.gun_at = now
        X.my_ammo = nil
        if V.is_gun then
            X.job(function() X.run("gun count", X.count_gun) end)
            X.my_ammo = string.format("%s + %d", X.loaded or "?", X.spare(X.gun_kind()))
        else X.loaded = nil end
    end
    local hp, max = tonumber(pstat.hp), tonumber(pstat.max)
    local me = "You  " .. (hp and max and max > 0 and X.tag.bar(hp, max) or "") .. (X.my_ammo and "   " .. X.my_ammo or "")
    X.tag.want("wrist", h.l.x, h.l.y + W.UP_M, h.l.z, me, X.set.wrist_size)
    if peer_present(now) then X.tag.want("wrist2", h.l.x, h.l.y + W.UP_M + W.LINE_M, h.l.z, X.tag.words(), X.set.wrist_size) else X.tag.want("wrist2") end
end

-- ---- (13.193, 1 Jan, the owner: "The bottle heal is over the right shoulder and left shoulder and then trigger to use so we can change that to yours"; "button pushes in vr would be great too"; grabbing and
-- feeling: "all of them are great") HEALING: a bottle in the left hand, held over the right arm for HEAL_S. It presses the game's own heal button (RTrigTop, as REFramework names it): the game picks
-- the bottle, plays its animation and takes it out of the bag. REFramework's own gesture (right hand behind the head, grip, trigger) looks for a bottle in re8vr.inventory, once a turn in
-- re8vr:update_player_gestures (READ: RE8VR.cpp, re8_vr.lua). That one call is wrapped and sees no inventory while mine is on; its block gesture goes on. His files are untouched; a wrap that fails leaves his as it is.
X.HEAL_M, X.HEAL_S = 0.22, 0.5
-- (13.194, the owner: "the health bottle should come from where praydogs had it") taken BEHIND THE HEAD, his own measure (READ in RE8VR.cpp: a fifth or more of the way backwards, 0.35 m at most). His was the right
-- hand; mine is the left, over either shoulder: the gun stays in the right one. The chest is for giving only.
function X.behind(p)
    if not p or p[2] > 0.10 then return false end
    local l = math.sqrt(p[1] * p[1] + p[2] * p[2] + p[3] * p[3])
    return l > 0.05 and l <= 0.35 and -p[3] / l >= 0.2
end
function X.heal(now, h, H)
    local it = H.list[H.i]
    local over = X.set.heal and it.remedy and dist(h.l, h.r) < X.HEAL_M and h.l.y > h.r.y + 0.04
    if not over then H.pour = nil return false end
    if not H.pour then H.pour = now end
    if now - (H.drip or -1) > 0.12 then H.drip = now V.buzz(0.05, 0.4, true) V.buzz(0.05, 0.3, false) end
    if now - H.pour < X.HEAL_S then return true end
    X.hold = nil
    CFG.vrplay.hold(nil)
    if X.push("RTrigTop", now) then X.n.healed = (X.n.healed or 0) + 1 X.note("heal: " .. it.label .. " over the arm, the heal button pressed") end
    return true
end
-- (13.201, 1 Jan) THE WRAP REFRAMEWORK REALLY CALLS. PROVEN in the simulator: re8vr is an object of its own (userdata); a function of the same name put into the table RE8VR is never looked at ("arm_calls" stayed 0), so since
-- 13.193 and 13.195 neither the heal nor the hands at walls did anything, and both said "wrapped". What the object is asked for goes through its metatable's __index: asked there first for the two names, everything else as
-- before. True only when the object then gives ours.
function X.wrap(name, make)
    local ok, yes = pcall(function()
        local mt, his = getmetatable(re8vr), re8vr[name]
        if type(mt) ~= "table" or not mt.__index or not his then return false end
        if not X.wraps then
            local W, before = {}, mt.__index
            mt.__index = function(t, k)
                local w = W[k]
                if w ~= nil then return w end
                if type(before) == "function" then return before(t, k) end
                return before[k]
            end
            X.wraps = W
        end
        local ours = make(his)
        X.wraps[name] = ours
        if re8vr[name] == ours then return true end
        X.wraps[name] = nil
        return false
    end)
    return ok and yes == true
end
function X.own_heal()
    local T = X.wrap("update_player_gestures", function(his) return function(self, ...) return X.gestures(his, self, ...) end end)
    if not T then X.heal_wrap = "REFramework's gesture call was not found: its heal over the shoulder is still there" return end
    X.heal_wrap = "wrapped"
end
function X.gestures(his, self, ...)
        local inv, hid = nil, false
        X.n.his_gestures = (X.n.his_gestures or 0) + 1 -- (0 in a report = the wrap is not what REFramework calls)
        if X.set.heal and V.on and V.was_active and not X.other then
            hid = pcall(function() inv = self.inventory if inv ~= nil then self.inventory = nil end end) and inv ~= nil
        end
        local ok, err = pcall(his, self, ...)
        if hid then pcall(function() self.inventory = inv end) end
        if not ok then error(err, 0) end
end

-- ---- (13.193) USING THINGS BY HAND. The game says itself what can be used now: app.InteractObjectBase.isDispTargetKeyHelp answers yes for the one whose button help is shown. When my hand is AT that thing the
-- game's own "use" is pressed: everything the other game is told, every lock and every rule stays as with the button, which goes on working. Items, drawers and the rest: grip. Doors and things with a button or
-- a switch: a push. AT it: near its own place, or (a door's place is its hinge) the sight ray from my eyes ends at the hand. Should the help never say yes, a grip looks for the nearest usable thing once.
-- So one still has to look at a thing to take it.
-- (13.194, the owner: "instead of an empty hand it can be an offhand or with a gun in it") The hand with the weapon too. Its grip is the aim as well, so it takes only from ARMED_M; its push counts
-- from the muzzle and has to be quicker; nothing for ARMED_SHOT_S after a shot. The off hand always could, unless it is on the gun: then the gun hand does it.
X.ARMED_M, X.ARMED_MS, X.ARMED_SHOT_S = 0.16, 0.4, 0.6
X.GRAB_M, X.PUSH_M, X.DOOR_M, X.PUSH_MS, X.USE_REST_S, X.LONG_S = 0.30, 0.15, 1.15, 0.25, 1.2, 6
function X.seen_target(obj, now)
    local T, addr = X.target, obj:get_address()
    if T and T.addr == addr and now - T.read < 0.3 then T.at = now return end
    local go = obj:call("get_GameObject")
    local p = go:call("get_Transform"):call("get_Position")
    X.target = { addr = addr, at = now, read = now, x = p.x, y = p.y, z = p.z, type = tostring(obj:get_type_definition():get_full_name()), name = tostring(go:call("get_Name")), go = go }
end
function X.watch_target()
    local td = sdk.find_type_definition("app.InteractObjectBase")
    local m = td and td:get_method("isDispTargetKeyHelp")
    if not m then X.target_why = "app.InteractObjectBase.isDispTargetKeyHelp was not found" return end
    local cur
    sdk.hook(m, function(args) cur = V.was_active and X.set.hands_on and args[2] or nil end, function(r)
        local a = cur
        cur = nil
        if a then
            X.n.help_asked = (X.n.help_asked or 0) + 1
            if sdk.to_int64(r) & 1 == 1 then X.n.help_yes = (X.n.help_yes or 0) + 1 pcall(function() X.seen_target(sdk.to_managed_object(a), os.clock()) end) end
        end
        return r
    end)
    X.target_why = "watched"
end
function X.find_usable(p, now) -- only after a grip that met nothing, and only while the help has never said yes
    if (X.n.help_yes or 0) > 0 or now - (X.find_at or -100) < 1 then return nil end
    X.find_at = now
    local best, near = nil, X.GRAB_M
    pcall(function()
        for _, c in ipairs(CFG.mold.items(sdk.call_native_func(sdk.get_native_singleton("via.SceneManager"), sdk.find_type_definition("via.SceneManager"), "get_CurrentScene"):call("findComponents(System.Type)", sdk.typeof("app.InteractObjectBase"))) or {}) do
            pcall(function()
                local q = c:call("get_GameObject"):call("get_Transform"):call("get_Position")
                local d = dist(p, q)
                if d < near and c:call("get_Enabled") == true and not c:get_type_definition():get_full_name():find("Auto") then best, near = c, d end
            end)
        end
    end)
    if best then X.seen_target(best, now) X.n.found_by_hand = (X.n.found_by_hand or 0) + 1 return X.target end
    return nil
end
function X.tip(p) -- what gets there first: the muzzle of the gun in that hand, else the hand
    local m = nil
    pcall(function() local q = re8vr.last_muzzle_pos m = { x = q.x, y = q.y, z = q.z } end)
    return m and dist(m, p) < 0.9 and m or p
end
function X.touching(p, now) -- is there something solid at the hand?
    local o, eye = state.local_pos, CFG.aim and CFG.aim.eye
    if not (o and eye) then return false end
    local l = dist(o, p)
    if l < 0.1 then return false end
    local k = (l + 0.08) / l
    return eye.blocked(o, { x = o.x + (p.x - o.x) * k, y = o.y + (p.y - o.y) * k, z = o.z + (p.z - o.z) * k }) == true
end
function X.hands_on(now, h, edges, free) -- returns the hand that used something with its grip
    local T = X.target
    if T and now - T.at > 0.25 then X.target, T = nil, nil end
    local used = nil
    for _, m in ipairs({ "l", "r" }) do
        local p, S = X.set.wall and X.goal(m) or h[m], X.hand or {} -- (13.195: where the controller is, the drawn hand stops at the wall)
        X.hand = S
        local s = S[m] or { }
        S[m] = s
        local dt = s.at and now - s.at or 0
        local ms = s.p and dt > 0.001 and dt < 0.15 and dist(p, s.p) / dt or 0
        if state.local_pos and s.p and dist(p, state.local_pos) < dist(s.p, state.local_pos) then ms = 0 end -- (a push goes away from me)
        s.ms = math.max(ms, (s.ms or 0) * 0.8)
        s.p, s.at = { x = p.x, y = p.y, z = p.z }, now
        if free[m] then
            local t = T or edges[m] and X.find_usable(p, now) or nil
            local door = t and t.type:find("Door") ~= nil
            local push = t and (door or t.type:find("SendF") ~= nil and not t.type:find("Auto"))
            local d = t and dist(p, t) or 99
            local armed = free[m] == "armed"
            local q = armed and push and X.tip(p) or p
            if q ~= p then d = dist(q, t) end
            local at = d < (push and not door and X.PUSH_M or armed and X.ARMED_M or X.GRAB_M) or push and d < (door and X.DOOR_M or 0.4) and X.touching(q, now)
            if at and not s.near then V.buzz(0.03, 0.25, m == "l") end
            if not at then s.done = nil end
            s.near = at
            if at and s.done == t.addr and t.type:find("LongPress") and now - s.since < X.LONG_S then X.push("Use", now) -- (kept pressed while the hand stays)
            elseif at and s.done ~= t.addr and now - (X.used_at or -100) > X.USE_REST_S and (edges[m] or push and s.ms > (armed and X.ARMED_MS or X.PUSH_MS) or not door and X.sink and X.sink.full and X.sink.addr == t.addr and X.sink.hand == m) and X.push("Use", now) then
                s.done, s.since, X.used_at = t.addr, now, now
                X.n.used = (X.n.used or 0) + 1
                V.buzz(0.1, 0.8, m == "l")
                X.note(string.format("used by hand: %s (%s), %.2f m from its place, %s", t.name, t.type, d, edges[m] and "grip" or "push"))
                if edges[m] then used = m end
            end
        else s.near, s.done = nil, nil end
    end
    return used
end

-- ---- (13.195, the owner: "when you are touching a wall hold Ethan's palm out and keep it like that as you have your hand up to the wall and the arm shouldnt extend any further than the wall, same when pushing a button, it
-- should depress and go back up as you press it") HANDS STOP AT WALLS. Once a turn (X.walls) the game's own ray, from my eyes through the place the controller asks for (the arm's goal as REFramework set it, NOT the joint: that
-- one is held back), finds the surface; two more beside it tell how it is turned. REFramework sets the arms in re8vr:update_hand_ik, several times a picture (READ: RE8VR.cpp): that call is wrapped, and for a hand at a wall the
-- arm is solved once more, its own way, with the goal in front of the surface. Empty open hand: palm flat on it, fingers as they point but rather up. Closed, pointing or full hand: only stopped. Where the palm is, is READ from the
-- knuckles (from little finger to index, and the way to the middle finger), not guessed. The joints are what the other game is sent, so it sees the same. Not with both hands on the gun: the aim stays what it is.
-- His files are untouched. NOT SEEN with a headset.
X.PALM_M, X.FIST_M, X.POINT_M, X.WALL_ON, X.WALL_OFF, X.WALL_DEEP, X.PROBE_S, X.SINK_M = 0.045, 0.06, 0.17, 0.12, 0.17, 0.25, 0.1, 0.012
X.wall = {}
local function dot(a, b) return a.x * b.x + a.y * b.y + a.z * b.z end
local function plus(a, b, k) return { x = a.x + b.x * k, y = a.y + b.y * k, z = a.z + b.z * k } end
local function cross(a, b) return { x = a.y * b.z - a.z * b.y, y = a.z * b.x - a.x * b.z, z = a.x * b.y - a.y * b.x } end
function X.goal(m) -- where the controller wants the hand
    local p = nil
    pcall(function() local q = m == "l" and re8vr.last_left_hand_position or m == "r" and re8vr.last_right_hand_position p = { x = q.x, y = q.y, z = q.z } end)
    return p and (p.x ~= 0 or p.y ~= 0 or p.z ~= 0) and state.local_pos and dist(p, state.local_pos) < V.HEAD_SANE_M and p or nil
end
function X.surface(p, known) -- a point of it and the way it faces, or nil
    local P, eye, blocked = CFG.vrplay, state.local_pos, CFG.aim.eye.blocked
    local l = dist(eye, p)
    if l < 0.15 then return nil end
    local d, far = P.unit(plus(p, eye, -1)), l + 0.36 -- (seen from the side the surface is further along the ray than it is from the hand; X.walls asks the true distance)
    local function hit(way)
        if blocked(eye, plus(eye, way, far + 0.1)) ~= true then return nil end
        local lo, hi = 0, far + 0.1
        for _ = 1, 11 do local mid = (lo + hi) / 2 if blocked(eye, plus(eye, way, mid)) == true then hi = mid else lo = mid end end
        return hi
    end
    if blocked(eye, plus(eye, d, far)) ~= true then return nil end
    local t = hit(d)
    if not t or not known and l - t > X.WALL_DEEP then return nil end -- (first touched near the surface: a hand under a table is not on it)
    local a = plus(eye, d, t)
    local u = P.unit(cross(d, math.abs(d.y) < 0.9 and { x = 0, y = 1, z = 0 } or { x = 1, y = 0, z = 0 }))
    local v, side = cross(d, u), {}
    for i, w in ipairs({ u, v }) do
        for _, k in ipairs({ 0.05 / l, -0.05 / l }) do
            local way = P.unit(plus(d, w, k))
            local s = hit(way)
            if s and math.abs(s - t) < 0.12 then side[i] = P.unit(plus(plus(eye, way, s), a, -1)) break end -- (not over an edge)
        end
    end
    local n = side[1] and side[2] and P.unit(cross(side[1], side[2])) or { x = -d.x, y = -d.y, z = -d.z }
    if dot(n, d) > 0 then n = { x = -n.x, y = -n.y, z = -n.z } end
    return a, n
end
function X.walls(now, grip, steady) -- once a turn: which hand is at what
    for _, m in ipairs({ "l", "r" }) do
        local W, p = X.wall[m], X.goal(m)
        if not p or steady then W = nil
        else
            if not W or now - W.at > X.PROBE_S then
                local a, n = X.surface(p, W ~= nil)
                if a and W then n = CFG.vrplay.unit(plus(W.n, n, 1)) or n end
                W = a and { a = a, n = n, at = now, since = W and W.since or now, w = W and W.w or 0, turn = W and W.turn or now } or nil
            end
            if W then
                W.d = dot(plus(p, W.a, -1), W.n)
                if W.d > (X.wall[m] and X.WALL_OFF or X.WALL_ON) then W = nil end
            end
        end
        if W then
            local T = X.target
            local thing = T and not T.type:find("Door") and not T.type:find("SendF") and dist(p, T) < 0.35 -- (reaching for something: no flat hand in front of it)
            W.point = grip[m] and not (m == "l" and X.hold) and not (m == "r" and X.weapon())
            W.palm = not grip[m] and not thing and not (m == "l" and X.hold) and not (m == "r" and X.weapon())
            W.sink = X.sink and X.sink.hand == m and X.sink.cur or 0
            W.w = math.max(0, math.min(1, W.w + (now - W.turn) / 0.12 * (W.palm and 1 or -1)))
            W.turn = now
            if not X.wall[m] then X.n.walls = (X.n.walls or 0) + 1 V.buzz(0.03, 0.3, m == "l") end
        end
        X.wall[m] = W
    end
    X.walls_at = now
end
function X.palm_of(m, xf) -- in the hand joint's own axes: the way the fingers go and the way the palm looks
    local K = X.palms or {}
    X.palms = K
    if K.xf ~= xf then K.xf, K.l, K.r = xf, nil, nil end
    if K[m] then return K[m] end
    local P, VH, s = CFG.vrplay, CFG.vrhands, m == "l" and "L_" or "R_"
    local function at(nm) local j = xf:call("getJointByName", s .. nm) local q = j and j:call("get_Position") return q and { x = q.x, y = q.y, z = q.z } or nil end
    local h, i, mid, little = at("Hand"), at("IndexF1"), at("MiddleF1"), at("PinkyF1")
    local q = h and VH.read(xf:call("getJointByName", s .. "Hand"), "get_Rotation")
    if not (q and i and mid and little) then return nil end
    local f, over = P.unit(plus(mid, h, -1)), P.unit(plus(i, little, -1))
    local p = f and over and P.unit(m == "l" and cross(f, over) or cross(over, f))
    if not p then return nil end
    K[m] = { f = P.turned(VH.inv(q), f), p = P.turned(VH.inv(q), p) }
    return K[m]
end
function X.arms() -- right after REFramework set them
    local now = os.clock()
    if not X.set.wall or not V.was_active or not X.walls_at or now - X.walls_at > 0.25 or not (X.wall.l or X.wall.r) or V.hands_why_not() then return end
    local _, xf = V.rig(now)
    if not xf then return end
    local P, VH = CFG.vrplay, CFG.vrhands
    local head = xf:call("getJointByName", "Head")
    local look = head and VH.read(head, "get_Rotation")
    for _, m in ipairs({ "l", "r" }) do
        local W = X.wall[m]
        local ik, goal = m == "l" and re8vr.left_hand_ik or m == "r" and re8vr.right_hand_ik, m == "l" and re8vr.left_hand_ik_transform or m == "r" and re8vr.right_hand_ik_transform
        if W and ik and goal then
            local q = goal:call("get_Position")
            local p, now_turn = { x = q.x, y = q.y, z = q.z }, VH.read(goal, "get_Rotation")
            local joint, B = VH.read(xf:call("getJointByName", m == "l" and "L_Hand" or "R_Hand"), "get_Rotation"), X.palm_of(m, xf)
            local d, want = dot(plus(p, W.a, -1), W.n), nil
            local room, w = X.FIST_M, W.w * math.max(0, math.min(1, (X.WALL_OFF - d) / (X.WALL_OFF - 0.09))) -- (let go of softly on the way back)
            if B and joint and now_turn then
                local f, into = P.turned(joint, B.f), { x = -W.n.x, y = -W.n.y, z = -W.n.z }
                if W.point then room = math.max(room, X.POINT_M * dot(f, into)) end
                if w > 0 then
                    local a = VH.mul(P.arc(P.turned(joint, B.p), into), joint)
                    local way = plus(f, { x = 0, y = 1, z = 0 }, 0.8)
                    way = P.unit(plus(way, W.n, -dot(way, W.n)))
                    local have = P.turned(a, B.f)
                    have = P.unit(plus(have, W.n, -dot(have, W.n)))
                    if way and have then a = VH.mul(P.arc(have, way), a) end
                    want = VH.mul(VH.mix(joint, a, w), VH.mul(VH.inv(joint), now_turn)) -- (the goal's turn that gives the joint this one)
                    room = room + (X.PALM_M - room) * w
                end
            end
            room = room - W.sink
            local to = d < room and room or want and d + (room - d) * w or d
            if want or to ~= d then
                p = plus(p, W.n, to - d)
                re8vr:set_hand_joints_to_tpose(ik)
                goal:call("set_Position", Vector3f.new(p.x, p.y, p.z))
                if want then goal:call("set_Rotation", Quaternion.new(want.w, want.x, want.y, want.z)) end
                ik:call("calc")
                X.n.held_back = (X.n.held_back or 0) + 1
            end
        end
    end
    if look then head:call("set_Rotation", Quaternion.new(look.w, look.x, look.y, look.z)) end -- (as his own code does)
end
function X.own_arms()
    local ok = X.wrap("update_hand_ik", function(his)
        return function(self, ...)
            his(self, ...)
            X.n.arm_calls = (X.n.arm_calls or 0) + 1 -- (0 in a report = the wrap is not what REFramework calls)
            X.run("walls", X.arms)
        end
    end)
    X.arms_why = ok and "wrapped" or "REFramework's arm call was not found: the hands go through walls"
end
-- A BUTTON GIVES WAY. Its moving piece: a joint of the thing (or of what it hangs under) with button / btn / push in its name, else the one joint besides the root. None: the hand stops, nothing moves, and the report names the
-- joints. It follows the hand in, SINK_M at most, and comes back with it. Written just before the picture; what the game's own animation does to it meanwhile is kept as the place it starts from.
function X.part(T)
    local K = X.parts or {}
    X.parts = K
    if K[T.addr] ~= nil then return K[T.addr] end
    local found, names, xf = false, {}, T.go:call("get_Transform")
    for _ = 1, 3 do
        if xf == nil or found then break end
        local js, own = CFG.mold.items(xf:call("get_Joints")) or {}, {}
        for _, j in ipairs(js) do
            local n = tostring(j:call("get_Name"))
            local low = n:lower()
            if #names < 20 then names[#names + 1] = n end
            if low ~= "root" then own[#own + 1] = j end
            if low:find("button") or low:find("btn") or low:find("push") then found = j break end
        end
        if not found and #own == 1 then found = own[1] end
        xf = xf:call("get_Parent")
    end
    K[T.addr] = found
    X.note("button " .. T.name .. ": " .. (found and "its moving piece is " .. tostring(found:call("get_Name")) or "no moving piece found") .. " (" .. table.concat(names, ", "):sub(1, 160) .. ")")
    return found
end
function X.press_in(now) -- once a turn, after X.walls
    local T, S, hand, want = X.target, X.sink, nil, 0
    if T and T.go and T.type:find("SendF") and not T.type:find("Auto") and not T.type:find("Door") then
        for _, m in ipairs({ "l", "r" }) do
            local W, p = X.wall[m], X.goal(m)
            if W and p and dist(p, T) < 0.3 then
                local room = W.palm and X.PALM_M or W.point and X.POINT_M * 0.8 or X.FIST_M
                local k = math.max(0, math.min(X.SINK_M, room - W.d))
                if k > want then want, hand = k, m end
            end
        end
    end
    if want > 0 and (not S or S.addr ~= T.addr) then
        if S then return end -- (the last one comes up first)
        S = { addr = T.addr, j = X.part(T), cur = 0, at = now, n = X.wall[hand].n }
        X.sink = S
    end
    if not S then return end
    S.cur = S.cur + (want - S.cur) * (1 - math.exp(-25 * math.min(0.1, now - S.at)))
    S.at, S.hand = now, hand or S.hand
    S.full = want >= X.SINK_M and S.cur > X.SINK_M * 0.8
    if want == 0 and S.cur < 0.0004 then S.cur, S.done = 0, true end
end
function X.sink_draw() -- just before the picture
    local S = X.sink
    if not S then return end
    if S.j then
        local q = S.j:call("get_Position")
        local p = { x = q.x, y = q.y, z = q.z }
        if not (S.wrote and dist(p, S.wrote) < 0.0005) then S.base = p end
        local to = plus(S.base, S.n, -S.cur)
        S.j:call("set_Position", Vector3f.new(to.x, to.y, to.z))
        S.wrote = to
    end
    if S.done then X.sink = nil X.n.buttons_sunk = (X.n.buttons_sunk or 0) + 1 end
end

-- ---- (13.193) FEELING IT. REFramework passes the game's own rumble on, the same to both hands. Added: the kick by the gun, in the hand that holds it (both when both do), a blow, and a heart under 30 % health.
X.KICK = { handgun = { 0.08, 0.7 }, shotgun = { 0.18, 1 }, magnum = { 0.16, 1 }, machinegun = { 0.05, 0.6 }, flame = { 0.12, 0.8 } }
function X.feel(now)
    local n, hp, max = state.gun_shot_n or 0, tonumber(pstat.hp), tonumber(pstat.max)
    if X.shot_n and n > X.shot_n then
        local k, both = X.KICK[X.gun_kind()] or X.KICK.handgun, false
        pcall(function() both = re8vr.was_gripping_weapon == true end)
        V.buzz(k[1], k[2], false)
        if both then V.buzz(k[1], k[2] * 0.7, true) end
        X.n.kicks = (X.n.kicks or 0) + 1
    end
    X.shot_n = n
    if hp and max and max > 0 then
        if X.felt_hp and X.felt_hp - hp > 1 then
            local s = math.min(1, 0.4 + (X.felt_hp - hp) / max * 2)
            V.buzz(0.2, s, true) V.buzz(0.2, s, false)
            X.n.blows = (X.n.blows or 0) + 1
        end
        if hp > 0 and hp < max * 0.3 and not pstat.downed then
            local t = now - (X.beat or -100)
            if t > 1.1 then X.beat, X.beat2 = now, true V.buzz(0.05, 0.35, true) V.buzz(0.05, 0.35, false)
            elseif X.beat2 and t > 0.25 then X.beat2 = nil V.buzz(0.05, 0.2, true) V.buzz(0.05, 0.2, false) end
        end
    end
    X.felt_hp = hp
end

-- ---- (13.193) DUCKING FOR REAL. Head DUCK_M under the height REFramework last centred the view at (sitting players: their own height counts): the game's crouch button, once. Which button that is depends on the
-- player's controls: the two likely ones are tried, and the game's own app.PlayerMovement.IsCrouch says whether it worked; that one is used from then on. No flag, no pressing. The game lowers the camera as well,
-- so the view is lifted by the same DUCK_M meanwhile (or I would look at the world from the floor). Up again: pressed again, only if it was I who crouched. HEIGHT IS A GUESS.
X.DUCK_M, X.UP_M, X.DUCK_KEYS, X.DUCK_TRY_S = 0.40, 0.22, { "RStickPush", "RRight" }, 0.9
function X.crouching()
    local v = nil
    pcall(function()
        local c = player_object():call("getComponent(System.Type)", sdk.typeof("app.PlayerMovement"))
        v = c:get_field("IsCrouch")
        if type(v) ~= "boolean" then v = c:get_field("<IsCrouch>k__BackingField") end
        if type(v) ~= "boolean" then v = c:call("get_IsCrouch") end
    end)
    if type(v) == "boolean" then return v end
    return nil
end
function X.lift(m) -- the view's own height, moved by m; only while the height is still the one I set
    local D = X.ducked
    local o = vrmod:get_standing_origin()
    if D.lifted and math.abs(o.y - D.y) > 0.01 then D.lifted = nil if m < 0 then return end end -- (centred anew meanwhile)
    o.y = o.y - m
    vrmod:set_standing_origin(o)
    D.lifted, D.y = m > 0 or nil, o.y
end
function X.duck(now)
    local D = X.ducked or { key = 1, tries = 0, at = -100 }
    X.ducked = D
    if now - (D.read or -1) < 0.1 then return end
    D.read = now
    local down = X.crouching()
    if down == nil then X.duck_why = "the game's crouch flag was not found: nothing is pressed" return end
    X.duck_why = "ready"
    if D.mine and not down and now - D.at > X.DUCK_TRY_S then D.mine, D.tries = nil, 9 end -- (stood up by the button or by the game: not again before I stood up myself)
    if D.lifted and not down then X.lift(-X.DUCK_M) end
    local o = vrmod:get_standing_origin()
    local under = o.y + (D.lifted and X.DUCK_M or 0) - vrmod:get_position(0).y
    if under > X.DUCK_M then
        if down then
            if D.wait then D.wait, D.mine, D.known = nil, true, true X.n.ducked = (X.n.ducked or 0) + 1 X.note("ducked: " .. X.DUCK_KEYS[D.key] .. " is the crouch button") end
            if D.mine and not D.lifted then X.lift(X.DUCK_M) end
        elseif not D.mine and now - D.at > X.DUCK_TRY_S and D.tries < 2 then
            if D.wait and not D.known then D.key = D.key % #X.DUCK_KEYS + 1 end -- (the last one did nothing)
            D.at, D.tries, D.wait = now, D.tries + 1, true
            X.push(X.DUCK_KEYS[D.key], now)
        end
    elseif under < X.UP_M then
        D.wait = nil
        if down and D.mine then
            if now - D.at > X.DUCK_TRY_S then D.at = now X.push(X.DUCK_KEYS[D.key], now) end -- (no room to stand up: asked again)
        else D.tries, D.mine = 0, nil end
    end
end
-- what the next step needs to know and nobody has written down: the names of the game's own displays that are on while one plays (to hide the ammunition), and the engine's words for darker edges
function X.names()
    local on, dark = {}, {}
    pcall(function() for _, r in ipairs(CFG.menu.guis or {}) do if r.vis and #on < 60 then on[#on + 1] = r.path end end end)
    pcall(function()
        for _, m in ipairs(sdk.find_type_definition("via.render.ToneMapping"):get_methods()) do
            local n = m:get_name()
            if n:lower():find("vignet") and #dark < 30 then dark[#dark + 1] = n .. " (" .. m:get_num_params() .. ")" end
        end
    end)
    return { displays_on = on, dark_edges = dark }
end

-- ---- (13.192) THE TORCH in the left hand; both hands on the gun: along the gun; the hand hanging down: where the game has it, on the head. Finding and turning it: CFG.vrplay (find_lamp, steer).
function X.torch(now, steady) -- once a turn: the way it should go
    local P = CFG.vrplay
    if not P.find_lamp then return end
    local c = X.set.torch and P.find_lamp(now) or nil
    local d, way = nil, nil
    if c and P.lamp_lit(c) then
        if steady then pcall(function() local m = re8vr.last_muzzle_forward d = P.unit({ x = m.x, y = m.y, z = m.z }) end) way = d and "g" or nil end
        if not d then
            local q = V.joints and CFG.vrhands.read(V.joints.l, "get_Rotation")
            d, way = q and P.turned(q, { x = 1, y = 0, z = 0 }) or nil, "h"
            if not d or d.y < (X.torch_way and -0.85 or -0.75) then d, way = nil, nil end
        end
    end
    X.torch_way, X.torch_dir, X.torch_at = way, d or X.torch_dir, now
    P.beam(way)
end
function X.torch_place() -- just before the picture
    local P, now = CFG.vrplay, os.clock()
    local c = P and P.lamp and P.lamp.c
    if not c then X.torch_k = 0 return end
    if CFG.busy and CFG.busy.busy then P.lamp.c, X.torch_k = nil, 0 return end -- (it goes down with the level)
    local on = X.torch_way and V.was_active and now - (X.torch_at or -100) < 0.3
    X.torch_k = math.max(0, math.min(1, (X.torch_k or 0) + (on and 1 or -1) * math.min(0.1, now - (X.torch_t or now)) * 5))
    X.torch_t = now
    local h = V.hands
    if not h or not X.torch_dir then P.lamp_back(c) return end
    local d = X.torch_dir
    P.steer(c, d, { x = h.l.x + d.x * 0.15, y = h.l.y + d.y * 0.15, z = h.l.z + d.z * 0.15 }, X.torch_k)
end

-- ---- (13.191) THROWING, the left hand lets go while it swings. Where it lands is worked out before anything leaves the bag, with the ray the mod uses for its drops (give.drop_spot): along the arc to the first
-- thing in the way, then down to the floor. No floor, or one out of reach (a pit, a roof), or an answer the game does not give: nothing is thrown.
X.THROW_MS, X.THROW_MAX, X.THROW_GAIN, X.THROW_S, X.UP_M, X.DOWN_M = 1.8, 9, 1.2, 3, 1.3, 2.0
function X.swing(h) -- every frame while something is held: the last 0.15 s of the hand
    local S, t = X.trace or {}, V.hands_at
    X.trace = S
    if S[#S] and S[#S].t == t then return end
    S[#S + 1] = { t = t, x = h.l.x, y = h.l.y, z = h.l.z }
    while #S > 1 and t - S[1].t > 0.15 do table.remove(S, 1) end
end
function X.speed() -- the fastest 0.03 s and more of it
    local S, best, v = X.trace or {}, 0, nil
    for i = 1, #S do for k = i + 1, #S do
        local dt = S[k].t - S[i].t
        if dt >= 0.03 then
            local s = dist(S[i], S[k]) / dt
            if s > best then best, v = s, { x = (S[k].x - S[i].x) / dt, y = (S[k].y - S[i].y) / dt, z = (S[k].z - S[i].z) / dt } end
            break
        end
    end end
    return best, v
end
function X.landing(f, feet) -- the place and the seconds, or nil and why
    local P, blocked = CFG.vrplay, CFG.aim.eye.blocked
    local a, t, STEP = P.along(f, 0), 0, 0.05
    while t < X.THROW_S do
        local b = P.along(f, t + STEP)
        local hit = blocked(a, b)
        if hit == nil then return nil, "the game gave no answer" end
        if hit then break end
        a, t = b, t + STEP
        if a.y < feet - X.DOWN_M - 1 then return nil, "no floor there" end
    end
    -- straight down from the last free place
    if blocked(a, { x = a.x, y = a.y - 5, z = a.z }) ~= true then return nil, "no floor there" end
    local lo, hi = a.y - 5, a.y
    for _ = 1, 9 do local mid = (lo + hi) / 2 if blocked(a, { x = a.x, y = mid, z = a.z }) == true then lo = mid else hi = mid end end
    if hi > feet + X.UP_M or hi < feet - X.DOWN_M then return nil, "it would lie out of reach" end
    return { x = a.x, y = hi + 0.03, z = a.z }, math.max(0.1, t + math.sqrt(2 * math.max(0, a.y - hi) / P.G) * 0.5)
end
function X.throw(h, H) -- true = it was a throw (also one that was refused)
    local eye, speed, v = state.local_pos, X.speed()
    if not X.set.throw or not eye or not v or speed < X.THROW_MS or not CFG.vrplay.throw or not api.give.throw then return false end
    if (h.l.x - eye.x) * v.x + (h.l.z - eye.z) * v.z <= 0 then return false end -- (towards me: the hand going back)
    local it = H.what == "item" and H.list[H.i] or H.what == "mag" and X.give_up_mag(H) or nil
    if it and it.mine then return false end
    if not it then V.tell("Not thrown: no ammunition to spare for this gun", 4, true) return true end
    local k = math.min(speed * X.THROW_GAIN, X.THROW_MAX) / speed
    local f = { kind = it.kind, x = h.l.x, y = h.l.y, z = h.l.z, vx = v.x * k, vy = v.y * k, vz = v.z * k }
    local p, s = X.landing(f, eye.y - CFG.EYE_HEIGHT)
    local ok, why = false, s
    if p then f.time = s ok, why = api.give.throw(it.id, it.n, p.x, p.y, p.z, s) end
    if ok then
        X.n.thrown = (X.n.thrown or 0) + 1
        CFG.vrplay.throw(f)
        V.buzz(0.1, 0.8, true)
        X.note(string.format("thrown: %s x%d at %.1f m/s, lands %.1f m away after %.1f s", it.label, it.n, speed * k, dist(p, eye), s))
    else
        X.n.not_thrown = (X.n.not_thrown or 0) + 1
        V.tell("Not thrown, it stays with you: " .. tostring(why), 4, true)
    end
    return true
end

-- ---- (13.190) fingers, from the buttons: all that REFramework tells a script, the same for every controller. A Valve Index's own finger tracking is not among it.
-- Grip alone = pointing. Grip + trigger = thumbs up. Grip + trigger + the thumb on A, B or the stick = a fist; grip near their hands = a fist too (fist bump). Nothing pressed = the game's own hand.
function X.keys(left) -- trigger, thumb
    local t, b = false, false
    pcall(function()
        local s = left and vrmod:get_left_joystick() or vrmod:get_right_joystick()
        t = vrmod:is_action_active(vrmod:get_action_trigger(), s) == true
        b = vrmod:is_action_active(vrmod:get_action_a_button(), s) == true or vrmod:is_action_active(vrmod:get_action_b_button(), s) == true or vrmod:is_action_active(vrmod:get_action_joystick_click(), s) == true
        if b then return end
        local a = left and vrmod:get_left_stick_axis() or vrmod:get_right_stick_axis()
        b = a ~= nil and a.x * a.x + a.y * a.y > 0.09
    end)
    return t, b
end
function X.shape(grip, trigger, thumb, fist)
    if grip then
        if fist or trigger and thumb then return "99999" end
        return trigger and "09999" or "70999"
    end
    return trigger and "46111" or nil
end
function X.fingers(h, gl, gr)
    local P, t = CFG.vrplay, X.their_hands()
    P.flip = X.set.finger_flip == true
    if not X.set.fingers then P.fingers(nil, nil) return end
    local function near(a) return t ~= nil and math.min(dist(a, t.l), dist(a, t.r)) < 0.5 end
    local l, r, steady = nil, nil, false
    pcall(function() steady = re8vr.was_gripping_weapon == true end)
    if X.hold then l = "66666" elseif not steady then local tr, th = X.keys(true) l = X.shape(gl, tr, th, near(h.l)) end
    if not X.weapon() then local tr, th = X.keys(false) r = X.shape(gr, tr, th, near(h.r)) end -- (a weapon in it: the game's own grip)
    if X.wall.l and X.wall.l.palm then l = "00000" end -- (13.195: flat on the wall)
    if X.wall.r and X.wall.r.palm then r = "00000" end
    P.fingers(l, r)
end
function X.pose_mine() -- just before PrepareRendering, as REFramework's own arms: after the animation, before the picture
    local P, now = CFG.vrplay, os.clock()
    if not (P and P.fingers) then return end
    if not V.was_active or CFG.busy and CFG.busy.busy then P.f_mine, P.hand_mine = nil, {} return end
    if not V.joints then return end
    local _, xf = V.rig(now)
    if not xf then return end
    if not P.learned and V.is_gun and not V.hands_why_not() and now - (X.learn_at or -100) > 1 then X.learn_at = now P.learn(xf) end
    P.pose(P.hand_mine, xf, P.f_mine, P.closes(), now)
end

-- ---- the left hand: one grip, one thing. Where it is when the grip closes decides what
function X.left(now, h, grip, edge)
    local H, S = X.hold, X.set
    if H then X.swing(h) else X.trace = nil end -- (13.191)
    if H and X.offer(now, h, H) then return end -- (13.190)
    if H and not grip then
        if H.what == "mag" and H.offered and X.near_them(h) then X.hand_over(H, H.offered) return end -- (13.190: put into their hand)
        X.hold = nil
        CFG.vrplay.hold(nil)
        if not X.near_them(h) and X.throw(h, H) then return end -- (13.191)
        if H.what == "mag" then X.n.mags_dropped = X.n.mags_dropped + 1 return end
        if not X.near_them(h) then X.n.put_back = X.n.put_back + 1 V.buzz(0.05, 0.3, true) return end
        X.hand_over(H, H.list[H.i])
        return
    end
    if H and H.what == "mag" then
        if not V.is_gun then X.hold = nil CFG.vrplay.hold(nil) return end
        if X.to_gun(h) < X.GUN_M and X.push("RLeft", now) then -- the game's own reload button
            X.hold, X.n.mags_in = nil, X.n.mags_in + 1
            CFG.vrplay.hold(nil, true)
            V.buzz(0.12, 1.0, true) V.buzz(0.12, 1.0, false)
            X.note("magazine in, the reload button pressed (" .. tostring(X.gun_name) .. ")")
        end
        return
    elseif H then
        if X.heal(now, h, H) then return end -- (13.193)
        local _, a, b = V.ab()
        if not a and not b then H.clear = true
        elseif H.clear and a then H.clear, H.i = nil, H.i % #H.list + 1 X.n.next_item = X.n.next_item + 1 X.say_item()
        elseif H.clear and b then X.hold, X.n.put_back = nil, X.n.put_back + 1 CFG.vrplay.hold(nil) V.buzz(0.05, 0.3, true) end
        return
    end
    local p = X.from_head(1)
    local back = S.heal and not X.other_mod(now) and X.behind(p)
    if back and not X.was_back and not grip then V.buzz(0.05, 0.3, true) end
    X.was_back = back
    if not grip then X.out_since, X.out_done = nil, false return end
    if not p then return end
    local steady, r = false, pstat.remote
    pcall(function() steady = re8vr.was_gripping_weapon == true end)
    if edge and not steady then
        X.out_done = false
        if back then
            local list = X.items()
            for i = #list, 1, -1 do if not list[i].remedy then table.remove(list, i) end end
            if #list == 0 then V.tell("No bottle in the bag", 4, true) return end
            X.hold = { what = "item", list = list, i = 1 }
            pcall(V.keep_buttons)
            V.buzz(0.08, 0.7, true)
            X.say_item()
            return
        elseif S.reload and V.is_gun and not X.other_mod(now) and X.inside(p, X.BELT) then
            X.hold = { what = "mag", kind = X.gun_kind() }
            X.n.mags = X.n.mags + 1
            CFG.vrplay.hold(X.hold.kind)
            V.buzz(0.08, 0.7, true)
            return
        elseif S.pass and peer_present(now) and X.inside(p, X.CHEST) and dist(h.l, h.r) > 0.22 and not (r and r.downed) then
            local list = X.items()
            for i = #list, 1, -1 do if list[i].mine then table.remove(list, i) end end -- (my last bottle: behind the head)
            if #list == 0 then V.tell("Nothing here that can be given (the last one of a kind stays with you)", 4, true) return end
            X.hold = { what = "item", list = list, i = 1 }
            X.n.took_item = X.n.took_item + 1
            pcall(V.keep_buttons)
            V.buzz(0.08, 0.7, true)
            X.say_item()
            return
        end
    end
    -- held out in front, away from the gun and not reaching for a downed player: pointing
    local out = S.point and not X.keys(true) and not steady and not X.out_done and peer_present(now) and p[3] > X.POINT_OUT_M and p[2] > -0.40 and p[2] < 0.25 and dist(h.l, h.r) > 0.25 and not (r and r.downed) and not X.near_them(h)
    if not out then X.out_since = nil return end
    X.out_since = X.out_since or now
    if now - X.out_since >= X.POINT_S then X.out_done, X.out_since = true, nil X.run("point", X.point, now, h) end
end

-- ---- WORDS THAT STAND IN THE WORLD. REFramework puts every picture of the game's menus that is drawn on the SCREEN in front of the face, and leaves alone what is drawn in the WORLD already (VR.cpp,
-- on_pre_gui_draw_element: only ViewType Screen is touched). So: an object of my own with the file of the game's subtitle panel, set to World, and of all its lines one text. Which line, and the states its
-- parents have while it is to be seen, is not guessed: it is read from the game's own panel while one of the mod's subtitles is up (T.study). Changes of words in the game's turn, the place in LockScene.
X.tag = { MAX_M = 40, NEAR = 0.7, WAIT_S = 5, list = {}, path = nil, studied = 0, why = "no subtitle was up yet" }
local T = X.tag
function T.each(el) -- the children, as a list
    local out = {}
    pcall(function() local c = el:call("get_Child") while c and #out < 64 do out[#out + 1] = c c = c:call("get_Next") end end)
    return out
end
function T.find(el, addr, way, depth) -- the way down to the element at addr: names and numbers
    for i, c in ipairs(T.each(el)) do
        way[#way + 1] = { i = i, name = tostring(c:call("get_Name")), el = c }
        if c:get_address() == addr then return way end
        if depth > 0 then local w = T.find(c, addr, way, depth - 1) if w then return w end end
        way[#way] = nil
    end
    return nil
end
function T.study() -- (in the game's turn)
    local label, cur = V.sub_panel(), V.s.cur
    if not label or not cur then return end
    local text = nil
    for _, x in ipairs(V.sub_lines(label)) do if x.text == cur.text then text = x.t break end end
    if not text then T.why = "the subtitle was not found in its panel" return end
    T.studied = T.studied + 1
    local gui = label:call("get_GameObject"):call("getComponent(System.Type)", sdk.typeof("via.gui.GUI"))
    local way = gui and T.find(gui:call("get_View"), text:get_address(), {}, 8)
    if not way then T.why = "the way to the text was not found" return end
    for _, w in ipairs(way) do
        pcall(function() w.state = w.el:call("get_PlayState") w.frame = w.el:call("get_PlayFrame") end)
        w.el = nil
    end
    T.asset, T.seg, T.out = gui:call("get_Asset"), nil, nil
    pcall(function() T.seg = gui:call("get_Segment") end)
    pcall(function() T.out = gui:call("get_RenderOutputID") end)
    if T.asset == nil then T.why = "the panel has no file" return end
    pcall(function() T.asset = T.asset:add_ref() end)
    T.path, T.why = way, nil
    local names = {}
    for _, w in ipairs(way) do names[#names + 1] = w.name .. "(" .. tostring(w.state) .. ")" end
    T.way = table.concat(names, "/")
    X.note("name tag: the words' place in the game's panel is known: " .. T.way:sub(1, 150))
end
function T.make(key) -- (in the game's turn)
    local t = { at = os.clock() }
    T.list[key] = t
    local tr = api.tracer
    local wrote = tr and tr.crumb_idle and tr.crumb_idle("vrtag", "the floating words: " .. key)
    local ok, err = pcall(function()
        local go, why = CFG.body.create("re7mp_vr_tag_" .. key)
        if not go then error(why) end
        t.go, t.xf = go, go:call("get_Transform")
        t.gui = go:call("createComponent", sdk.typeof("via.gui.GUI"))
        if T.seg ~= nil then pcall(t.gui.call, t.gui, "set_Segment", T.seg) end
        if T.out ~= nil then pcall(t.gui.call, t.gui, "set_RenderOutputID", T.out) end
        t.gui:call("set_Asset", T.asset)
    end)
    if wrote then pcall(tr.crumb, "clean", "the floating words' call finished") end
    if not ok then t.bad = tostring(err):sub(1, 160) X.n.tag_failed = X.n.tag_failed + 1 X.note("name tag: " .. t.bad) end
end
function T.drop(t, why)
    t.bad, t.text_el = why, nil
    X.n.tag_failed = X.n.tag_failed + 1
    pcall(function() t.go:call("set_DrawSelf", false) end)
    X.note("name tag: " .. why)
end
function T.ready(t) -- (in the game's turn) the file is loaded a moment later: then to the world, and everything but the one line off
    local view = t.gui:call("get_View")
    if view == nil then if os.clock() - t.at > T.WAIT_S then T.drop(t, "its file did not load") end return false end
    view:call("set_ViewType", 1) -- (via.gui.ViewType: Screen 0, World 1)
    if tonumber(view:call("get_ViewType")) ~= 1 then T.drop(t, "it would not be put into the world") return false end
    pcall(view.call, view, "set_Overlay", true) -- (both as VR.cpp sets them: no double picture, no tint)
    pcall(view.call, view, "set_Detonemap", true)
    local el = view
    for _, w in ipairs(T.path) do
        local next_el = nil
        for i, c in ipairs(T.each(el)) do if i == w.i and tostring(c:call("get_Name")) == w.name then next_el = c else pcall(c.call, c, "set_Visible", false) end end
        if not next_el then if os.clock() - t.at > T.WAIT_S then T.drop(t, "its line " .. w.name .. " is not there") end return false end
        el = next_el
        pcall(el.call, el, "set_Visible", true)
        if w.state ~= nil then pcall(el.call, el, "set_PlayState", w.state) end
        if w.frame ~= nil then pcall(el.call, el, "set_PlayFrame", w.frame) end
        pcall(el.call, el, "set_Position", Vector3f.new(0, 0, 0))
    end
    t.text_el = el
    X.n.tags = X.n.tags + 1
    return true
end
function T.want(key, x, y, z, text, k) -- k: a size of its own (13.192: near my eyes); what a label should say and where; text nil = nothing
    local t = T.list[key]
    if text == nil then if t then t.want = nil end return end
    if not t then if not T.asked then T.asked = true if not X.job(function() T.asked = nil X.run("tag", T.make, key) end) then T.asked = nil end end return end
    t.x, t.y, t.z, t.want, t.k = x, y, z, text, k
end
function T.work() -- (in the game's turn, 5 times a second)
    for _, t in pairs(T.list) do
        if not t.bad and t.go and (t.text_el or T.ready(t)) then
            local show = t.want ~= nil
            if show and t.said ~= t.want then t.text_el:call("set_Message", t.want) t.said = t.want end
            if show ~= t.shown then t.go:call("set_DrawSelf", show) t.shown = show end
        end
    end
end
function T.place() -- LockScene: upright, turned to my eyes, as large from afar as at 3 m
    local head = state.local_pos
    if not head then return end
    for _, t in pairs(T.list) do
        if t.xf and t.x and t.shown and not t.bad then
            local dx, dz, d = t.x - head.x, t.z - head.z, dist(head, t)
            local half, s = math.atan(dx, dz) / 2, X.set.tag_size * (t.k or math.max(1, d / 3))
            t.xf:call("set_Position", Vector3f.new(t.x, t.y, t.z))
            t.xf:call("set_Rotation", Quaternion.new(math.cos(half), 0, math.sin(half), 0))
            t.xf:call("set_LocalScale", Vector3f.new(s, s, s))
        end
    end
end
function T.words() -- the other player's name and health
    local r = pstat.remote
    local name = tostring(state.remote_name or "Player")
    if r and r.dead then return name .. "  (dead)" elseif r and r.downed then return name .. "  DOWN: hold grip on them" end
    local hp, max = r and tonumber(r.hp), r and tonumber(r.max)
    if not hp or not max or max <= 0 then return name end
    return name .. "  " .. T.bar(hp, max)
end
function T.bar(hp, max)
    local k = math.max(0, math.min(10, math.ceil(hp / max * 10)))
    return "[" .. string.rep("|", k) .. string.rep(".", 10 - k) .. "]"
end
function T.tick(now)
    if api.tracer and api.tracer.vrtag_suspect then T.why = "off this time: the last session ended while it was made" return end
    if CFG.busy and CFG.busy.busy then T.list = {} X.spot = nil return end -- (the objects go down with the level: made anew after it)
    if not X.set.tag and not X.set.wrist and next(T.list) == nil then return end
    if not (CFG.body and CFG.body.create and CFG.marg and CFG.marg.jobs) then T.why = "the main script cannot make objects" return end
    if not T.path then
        if not peer_present(now) then return end
        T.since = T.since or now
        if not T.asked_line and now - T.since > 10 and not V.s.cur and #V.s.q == 0 then T.asked_line = true V.tell("VR co-op is on. " .. tostring(state.remote_name or "The other player") .. " is here") end -- (a line of mine must be up once: see above)
        if V.s.cur and V.s.cur.up and now - V.s.cur.at > 1 and now - (T.study_at or -100) > 1 and T.studied < 20 then T.study_at = now X.job(function() X.run("tag", T.study) end) end
        return
    end
    local p, head = state.render_pos or state.remote and state.remote.pos, state.local_pos
    local d = p and head and dist(p, head)
    if X.set.tag and d and peer_present(now) and d > T.NEAR and d < T.MAX_M then T.want("them", p.x, p.y + X.set.tag_up, p.z, T.words()) else T.want("them") end
    local s = X.spot
    if s and (now > s.till or not X.set.tag) then X.spot, s = nil, nil end
    if s then T.want("spot", s.x, s.y + 0.15, s.z, s.text) else T.want("spot") end
    if now - (T.at or -100) > 0.2 then T.at = now X.job(function() X.run("tag", T.work) end) end
end

-- ---- once a turn, from V.frame, with a headset on and the controllers awake
function X.tick(now)
    X.run("tag", T.tick, now)
    if X.set.feel and not (CFG.busy and CFG.busy.busy) then X.run("feel", X.feel, now) else X.felt_hp, X.shot_n = nil, nil end -- (13.193)
    if not (CFG.vrplay and CFG.vrplay.fingers) then return end -- (13.190: an older re7mp.lua than this file: an error a frame here would switch the whole add-on off)
    local gl, gr = V.grips()
    local el, er = gl and not X.was_l, gr and not X.was_r
    X.was_l, X.was_r = gl, gr
    local h = V.my_hands(now)
    if not h or not X.free(now) then
        if X.hold then X.hold = nil X.n.put_back = X.n.put_back + 1 CFG.vrplay.hold(nil) end
        if X.ducked and X.ducked.lifted and CFG.busy and CFG.busy.busy then X.run("duck", X.lift, -X.DUCK_M) end -- (13.193)
        X.over, X.out_since, X.last, X.took = nil, nil, nil, nil
        if CFG.vrplay.fingers then CFG.vrplay.fingers(nil, nil) end
        X.wrist_on, X.wrist_since, X.torch_way = nil, nil, nil
        X.wall = {} -- (13.195)
        if CFG.busy and CFG.busy.busy then X.sink, X.parts, X.palms = nil, nil, nil elseif X.sink then X.run("buttons", X.press_in, now) end
        T.want("wrist") T.want("wrist2")
        if CFG.vrplay.beam then CFG.vrplay.beam(nil) end
        return
    end
    if X.set.wall and CFG.vrplay.arc then -- (13.195)
        local both = false
        pcall(function() both = re8vr.was_gripping_weapon == true end)
        X.run("walls", X.walls, now, { l = gl, r = gr }, both)
        X.run("buttons", X.press_in, now)
    else X.wall = {} end
    X.run("fingers", X.fingers, h, gl, gr) -- (13.190)
    if X.set.duck and not re8vr.is_in_cutscene then X.run("duck", X.duck, now) elseif X.ducked and X.ducked.lifted then X.run("duck", X.lift, -X.DUCK_M) end -- (13.193)
    local steady = false
    pcall(function() steady = re8vr.was_gripping_weapon == true end)
    X.run("wrist", X.wrist, now, h, steady) -- (13.192)
    X.run("torch", X.torch, now, steady)
    -- a hand that took something does nothing else until it opens again
    if not X.hold then X.took = X.run("take", X.take, h, el, er) or X.took end
    if X.set.hands_on and not X.hold and not X.took and not X.other_mod(now) then -- (13.193)
        X.took = X.run("hands_on", X.hands_on, now, h, { l = el, r = er }, { l = not steady and not CFG.vrplay.offer, r = not CFG.vrplay.offer and (not X.weapon() or now - (state.gun_shot_at or -100) > X.ARMED_SHOT_S and "armed") })
    end
    if X.took == "l" then if gl then gl, el = false, false else X.took = nil end elseif X.took == "r" then if gr then gr, er = false, false else X.took = nil end end
    X.run("left hand", X.left, now, h, gl, el)
    if er and X.set.heal and not X.other_mod(now) and X.behind(X.from_head(2)) then V.tell("The bottle: with the left hand, over either shoulder", 3, true) end -- (13.194)
    if X.set.holsters and not X.other_mod(now) then X.run("holsters", X.holsters, now, gr, er) end
    if X.set.touch and not CFG.vrplay.offer then X.run("touch", X.touch, now, h, gl, gr) end
end
function X.stop() -- the headset is off
    X.hold, X.press, X.was_l, X.was_r, X.last = nil, nil, false, false, nil
    if CFG.vrplay then pcall(CFG.vrplay.hold, nil) pcall(CFG.vrplay.fingers, nil, nil) pcall(CFG.vrplay.beam, nil) end
    for _, t in pairs(T.list) do t.want = nil end
    X.job(function() X.run("tag", T.work) end)
end
function X.report()
    local tags = {}
    for k, t in pairs(T.list) do tags[k] = t.bad or t.text_el and (t.shown and "shown: " .. tostring(t.said) or "made, hidden") or "its file is loading" end
    return { about = "13.189: co-op with the hands (name tag, high five, pointing, passing, holsters, reloading by hand)", settings = X.set, vr_reloaded = X.other == true, counts = X.n, tags = tags, tag_why_not = T.why, tag_way = T.way,
        switched_off = X.off, errors = X.err, last_error = X.last_error, gun_name = X.gun_name, heal_over_shoulder = X.heal_wrap, hands_at_walls = X.arms_why, duck = X.duck_why, duck_button = X.ducked and X.ducked.known and X.DUCK_KEYS[X.ducked.key], names = X.names(), use_by_hand = X.target_why, last_target = X.target and (X.target.name .. " (" .. X.target.type .. ")"), left_hand_from_head = V.was_active and select(2, pcall(X.from_head, 1)) or nil, right_hand_from_head = V.was_active and select(2, pcall(X.from_head, 2)) or nil, lines = X.log }
end
-- the switches: REFramework's window (Insert) > Script Generated UI > RE7 Multiplayer: VR
if re.on_draw_ui then re.on_draw_ui(function()
    if not imgui.tree_node("RE7 Multiplayer: VR") then return end
    local any = false
    for _, l in ipairs(X.LABELS) do
        local c, v = imgui.checkbox(l[2], X.set[l[1]])
        if c then X.set[l[1]], any = v, true end
        if X.off[l[1]] then imgui.text("   off after errors: " .. X.off[l[1]]) end
    end
    local c, v = imgui.slider_float("Size of the floating name", X.set.tag_size, 0.01, 1.0)
    if c then X.set.tag_size, any = v, true end
    c, v = imgui.slider_float("Size of the words at the wrist", X.set.wrist_size, 0.02, 1.0)
    if c then X.set.wrist_size, any = v, true end
    c, v = imgui.slider_float("Height of the floating name over their eyes (m)", X.set.tag_up, 0.1, 1.0)
    if c then X.set.tag_up, any = v, true end
    if X.other then imgui.text("VR Reloaded is running: holsters and reloading are its own") end
    if any then pcall(json.dump_file, X.FILE, X.set) end
    imgui.tree_pop()
end) end

-- ---------------------------------------------------------------- every frame
function V.frame()
    if not V.on then return end
    local now = os.clock()
    -- (13.162) once a turn of the game: REFramework shows more than one picture a turn with a headset (see CFG.turn in re7mp.lua)
    local T = CFG.turn
    if T and T.hooked and V.turn == T.n and now - (V.turn_at or -100) < 0.05 then V.n.pictures = (V.n.pictures or 0) + 1 return end
    V.turn, V.turn_at = T and T.n, now
    V.blink_tick(now)
    V.look_awake(now)
    if V.s.cur or #V.s.q > 0 or #V.s.left > 0 then V.sub_tick(now, not V.headset()) end
    local act = V.active()
    if act ~= V.was_active then
        V.was_active = act
        V.note(act and "headset and controllers on: VR swings, the VR revive and my real hands are on" or "headset off or controllers asleep: nothing VR runs")
        if not act then
            V.hands, V.hc_addr, V.m.win = nil, nil, nil
            V.stop_hands("the headset is off or the controllers sleep")
            pcall(V.x.stop)
        end
    end
    if not act then return end
    -- the swing hook goes in the first time a headset is on: a player who ticked the box but plays without one never has it
    if not V.hooked and not V.hook_tried then
        V.hook_tried = true
        local okh, errh = pcall(V.install_hook)
        if not okh then V.hook_why = "the hook failed: " .. tostring(errh):sub(1, 200) V.note(V.hook_why) end
    end
    -- (13.55) the other moments the hands may be read at (V.m): asked for the first time a headset is on, for the same reason as the hook
    if not V.moments_on then
        V.moments_on = true
        pcall(re.on_application_entry, "LockScene", V.guarded(function() if V.was_active then V.x.run("tag", V.x.tag.place) end end)) -- (13.189) the floating words' place
        if re.on_pre_application_entry then pcall(re.on_pre_application_entry, "PrepareRendering", V.guarded(function() V.x.run("fingers", V.x.pose_mine) V.x.run("buttons", V.x.sink_draw) V.x.run("torch", V.x.torch_place) end)) end
        V.x.run("heal", V.x.own_heal) -- (13.193)
        V.x.run("hands_on", V.x.watch_target)
        V.x.run("walls", V.x.own_arms) -- (13.195)
        pcall(V.keep_buttons) -- (13.190)
        for _, nm in ipairs(V.m.ORDER) do
            if nm ~= "PrepareRendering" and nm ~= "frame" then pcall(re.on_application_entry, nm, V.guarded(function() V.at(nm) end)) end
        end
    end
    V.n.frames = V.n.frames + 1
    V.moments(now)
    V.at("frame")
    V.refresh_weapon(now)
    V.swing_tick(now)
    V.revive_tick(now)
    V.call_tick(now)
    V.x.tick(now) -- (13.189)
    V.find_tick(now)
    V.notice_tick(now)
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
                pcall(V.blink_tick, os.clock(), true) -- (13.55: never left black, and their game lets go of my hands)
                pcall(V.sub_tick, os.clock(), true) -- (13.60: no words left standing)
                pcall(V.stop_hands, "the add-on switched itself off")
            end
        end
    end
end

-- For the debug file (re7mp.lua: vr_addon). It should answer every open question of docs/ROADMAP.md, "VR", by itself.
function V.report()
    local now = os.clock()
    local W, P = V.m, V.p
    local function cm(x) return x and math.floor(x * 1000 + 0.5) / 10 or nil end
    local moments = {}
    for _, nm in ipairs(W.ORDER) do
        local e = W.by[nm]
        moments[nm] = e and { off_cm_last = cm(e.avg), off_cm_worst = cm(e.worst), measured = e.windows } or "no reads"
    end
    local runtime = nil
    pcall(function() runtime = vrmod:is_openxr_loaded() and "OpenXR" or (vrmod:is_openvr_loaded() and "OpenVR (SteamVR)" or "none") end)
    return {
        about = "13.36 and 13.55: the VR add-on (addons/vr.lua). VR swings, the revive by grip (3 s) or by holding hands with a downed VR player (1 s, kind 62), my real hands and head on my body in "
            .. "the other game (kind 65; their side is vr_hands in THEIR file), the left hand up for ping / go to them, a black moment for forced moves. Not run with a headset before this file.",
        on = V.on, off_why = V.off_why, headset_now = V.active(), runtime = runtime, hooked = V.hooked, hook_why = V.hook_why, weapon_hit_controller_known = V.hc_addr ~= nil,
        holding_a_gun = V.is_gun, a_gun_had_a_hit_controller = V.gun_has_hc == true,
        hands_moment = { about = "which moment of the frame shows the hands on the controllers: the smallest off_cm wins, over " .. math.floor(W.BAD_M * 100) .. " cm at all of them = not sent",
            used = W.best, compared = W.compare, best_off_cm = cm(W.low), too_far = W.far ~= nil, windows = W.windows, changed = W.changed, by_moment = moments, second_opinion = W.reach },
        hands_sent = { on_now = P.on, not_because = P.why, times_not_because = P.whys, counts = CFG.vrhands and CFG.vrhands.n and { sent = CFG.vrhands.n.sent, stops = CFG.vrhands.n.sent_stop } or nil,
            with_head = P.head_n, head_left_out = P.head_out, head_why = P.head_why, head_rest_vs_animation_deg = P.rest_off and math.floor(P.rest_off) or nil,
            head_from_body_deg = P.apart_n > 0 and { average = math.floor(P.apart_sum / P.apart_n * 10) / 10, most = math.floor(P.apart_max) } or nil },
        watching = { camera_frames = V.n.cam_frames, headset_step_most_cm = cm(V.cam_step_max), step_not_believed = V.n.cam_far },
        black_moments = { made = V.n.blinks, the_game_said_black = V.n.blink_seen, no_fade_found = V.n.blink_none, not_clear_before = V.n.blink_not_clear },
        hands_now = V.hands and (now - V.hands_at < 1) and {
            left = string.format("%.2f %.2f %.2f", V.hands.l.x, V.hands.l.y, V.hands.l.z), right = string.format("%.2f %.2f %.2f", V.hands.r.x, V.hands.r.y, V.hands.r.z),
            head = state.local_pos and string.format("%.2f %.2f %.2f", state.local_pos.x, state.local_pos.y, state.local_pos.z) or nil,
            believable = not V.hands_bad } or nil,
        their_hands_age_s = V.their and math.floor((now - V.their.at) * 10) / 10 or nil,
        words = { about = "13.60: the mod's messages as subtitles of the game (nothing the mod draws itself is seen in a headset)", on = V.s.on, showing = V.s.cur and V.s.cur.text or nil, waiting = #V.s.q, still_to_take_down = #V.s.left,
            counts = V.s.n, last_error = V.s.last_error },
        play = select(2, pcall(V.x.report)), -- 13.189
        controllers_still = V.asleep == true, menu_inputs = V.call.inputs, buttons_kept_from_the_game = V.pad_hook,
        errors = V.errors, last_error = V.last_error, counts = V.n, lines = V.lines,
        settings = { grip_s = V.GRIP_S, hands_s = V.HANDS_S, over_m = V.OVER_M, hands_m = V.HANDS_M, swing_gap_s = V.SWING_GAP_S, go_s = V.call.GO_S },
    }
end

re.on_application_entry("PrepareRendering", V.guarded(function() if V.was_active then V.at("PrepareRendering") end end)) -- (13.60: V.frame says whether a headset is on: nothing to ask here without one)
re.on_frame(V.guarded(V.frame))
end
