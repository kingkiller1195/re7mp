-- (13.55) MADE-UP VR HANDS, for the two-copy test rig only: shows the stand-in's real-hands code (CFG.vrhands in re7mp.lua) without a headset. Not shipped, not loaded by the mod, no switch in the
-- menu: it does nothing unless somebody feeds it to a running copy of the rig, whose driver gives it T, CFG and api:
--     twin.py lua A - < re7mp/tools/vr_fake_hands.lua        copy A sends my Ethan's own turns with both arms and the head waving, about 15 a second
--     twin.py lua A "T.vr_fake_stop()"                       stops it (copy B lets go of the arms at once)
--     twin.py lua B "local r = CFG.vrhands.report() return r.shown_now, r.weight, r.animation_because, r.counts.frames, r.counts.gap_worst, r.rig and r.rig.R_Wep_hangs_on"
-- Look at in copy B: the arms and head wave (4 s a round), legs and hips keep the walk; the gun stays in the hand and there is only one; the sleeves are not wrung out; a cutscene, a grab, going
-- down or a ladder in copy A gives the arms back to the animation in copy B (this file goes on sending through it: what is seen is copy B's own giving way).
if type(T) ~= "table" or type(T.every) ~= "table" then return "this is for the two-copy test rig (no T.every here)" end
local VH = CFG and CFG.vrhands
if not (VH and VH.pack) then return "this re7mp.lua has no CFG.vrhands (older than 13.55)" end
local seq, at, sent, failed = 0, -100, 0, nil
local function about(x, y, z, deg) -- a turn of deg degrees about an axis
    local h = math.rad(deg) / 2
    return { x = x * math.sin(h), y = y * math.sin(h), z = z * math.sin(h), w = math.cos(h) }
end
function T.vr_fake_stop()
    T.every.vr_fake = nil
    VH.send("0")
    return string.format("stopped after %d messages%s", sent, failed and ("; last failure: " .. failed) or "")
end
T.every.vr_fake = function(now)
    if now - at < 1 / 15 then return end
    at = now
    local go = api.player_object()
    if not go then failed = "no player" return end
    local xf = go:call("get_Transform")
    local root = VH.read(xf, "get_Rotation")
    if not root then failed = "no turn from the player object" return end
    local wave, list = math.sin(now * math.pi / 2), {}
    for i, nm in ipairs(VH.NAMES) do
        local j = xf:call("getJointByName", nm)
        if not j then failed = "no joint " .. nm return end
        local q = VH.read(j, i == 1 and "get_Rotation" or "get_LocalRotation")
        if not q then failed = "no turn from " .. nm return end
        if i == 1 then q = VH.mul(VH.inv(root), q)
        elseif nm == "Head" then q = VH.mul(q, about(0, 1, 0, 35 * wave))
        elseif nm:find("UpperArm") then q = VH.mul(q, about(0, 0, 1, 40 * wave))
        elseif nm:find("Forearm") then q = VH.mul(q, about(0, 1, 0, 30 * wave)) end
        list[i] = q
    end
    seq = seq + 1
    local text = VH.pack(seq, true, VH.yaw_of(root), list)
    if not text then failed = "could not be packed" return end
    VH.send(text)
    sent = sent + 1
end
return "made-up VR hands go out; T.vr_fake_stop() ends it"
