-- Ethan's friend (re7mp add-on): an AI helper you play with alone. Not a script of its own: re7mp.lua loads it with require("re7mp/friend") and hands it what it needs.
-- The launcher's "Ethan's friend add-on..." button puts it in reframework/autorun/re7mp/friend.lua. It was part of re7mp.lua until 12.156; the code is the same.
-- re7mp-addon: friend
return function(api)
local CFG, FILES, chat_add, enemy, enemy_is_dead, find_enemy_roots, finite, inactive_flags, inventory_items, items, net_send, peer_present, pstat, read_health, read_motion, say, state =
    api.CFG, api.FILES, api.chat_add, api.enemy, api.enemy_is_dead, api.find_enemy_roots, api.finite, api.inactive_flags, api.inventory_items, api.items, api.net_send, api.peer_present, api.pstat, api.read_health, api.read_motion, api.say, api.state
local H = api.CFG.apiH

-- (10.5) ETHAN'S FRIEND (the "loopback bot" until 10.4): an AI helper you play the game with, alone. It is NOT a network player: no real peer is
-- involved, re7mp.exe plays it over 127.0.0.1 in its "Ethan's friend" mode (the old exe calls it "Loopback Bot": both names are accepted), and
-- nothing in this module runs while a real player is connected (CFG.friend.present() is false then).
--   * Its look is chosen in re7mp.exe ("Appear as", the exe says "char" for it); your own character is not touched.
--   * (10.8) IT HAS ITS OWN WEAPONS AND AMMO. Before 10.8 weapons and ammo were shared with you and it had none; now a weapon or ammo you give it (F7 then; 13.69: see CFG.friend.catch,
--     within 3 m) leaves your inventory and is kept by it, like everything else, and it shoots with them (CFG.friend.fight below).
--   * It has its OWN inventory: what you give it (a discard next to it, 13.69) leaves yours and is kept here, in re7mp/friend.json, so a restart does not lose it.
--     It uses healing items on itself and on you; weapons and ammo go into its shots. (13.69) Its menu gives things back.
CFG.friend = {
    NAME = "Ethan's friend", OLD_NAME = "Loopback Bot",
    SHARED = {}, -- (10.8) was { [1] = true, [2] = true, [8] = true }: weapons and ammo were shared with you and refused as gifts. Now it carries and uses its own: nothing is shared
    inv = {}, loaded = false, taken = 0, refused_shared = 0, refused_unread = 0, last = "nothing given to it yet", last_refused = nil, saves = 0, save_errors = 0,
    MAX_KINDS = 60,
    -- (10.9) its crouching body: how high it stands above its floor (m, -2 .. 0.6; its camera is pinned at the standing height, so 0 = feet on the floor) and how fast it gets down
    crouch_lift = 0.0, CROUCH_BLEND = 16.0,
}

function CFG.friend.is_name(n) return n == CFG.friend.NAME or n == CFG.friend.OLD_NAME end

-- Is the other player Ethan's friend right now (and not a real player)?
function CFG.friend.present() return CFG.friend.is_name(state.remote_name) end

-- (10.10) "the crouch is in the ground again; it works for a second or 2 when I start crouching but then the model goes into the ground".
-- A fixed number of metres cannot be right: how deep a crouch clip puts the feet below the root depends on the clip, the model and the size (10.8 stood
-- the body up 0.5 m + the slider and it floated; 10.9 stood it up by the slider alone, 0 m, and it sank; your 0.4 in the old slider no longer reached the
-- friend). So the friend now MEASURES its own feet: while it is crouched, the lowest of its toe joints is read (world height, from the body I made) and the body
-- is stood up until that toe is as high above the floor as it was when the friend was standing (the median of its last standing readings; 0.03 m before
-- there is one). The slider is added on top as a fine tune. The numbers are in friend.json / debug.json (crouch.feet).
CFG.friend.ground = {
    on = true, MAX_UP = 1.2, MAX_DOWN = -0.3, SMOOTH = 14.0, RING_EVERY = 0.25, RING_N = 24, SOLE_TOES = 0.03, SOLE_FEET = 0.08, CR_MIN = 0.05,
    SETS = { { key = "toes", names = { "R_Toe", "L_Toe" } }, { key = "feet", names = { "R_Foot", "L_Foot" } } },
    xf = nil, set = nil, joints = nil, ring = {}, ring_at = -10, ref = nil, low = nil, need = 0, lift = 0, at = -10, reads = 0, failures = 0,
    standing_samples = 0, crouch_logged = false, why = "no reading yet", last_err = nil, notes = 0,
}

do
    local G = CFG.friend.ground

    local function median(t)
        local c = {}
        for i, v in ipairs(t) do c[i] = v end
        table.sort(c)
        local n = #c
        if n == 0 then return nil end
        if n % 2 == 1 then return c[(n + 1) / 2] end
        return (c[n / 2] + c[n / 2 + 1]) / 2
    end
    G.median = median

    -- The lowest foot joint of the body, in metres above the body object's own position (world metres: the size is in it). Returns the number and the joint set used.
    function G.read(xf)
        if G.xf ~= xf then -- a new body: nothing of the old one is kept
            G.xf, G.set, G.joints, G.ring, G.ref, G.ring_at = xf, nil, nil, {}, nil, -10
        end
        if G.joints == nil then
            for _, S in ipairs(G.SETS) do
                local js = {}
                for _, nm in ipairs(S.names) do
                    local ok, j = pcall(function() return xf:call("getJointByName", nm) end)
                    if ok and j then js[#js + 1] = j end
                end
                if #js > 0 then G.joints, G.set = js, S.key break end
            end
            if G.joints == nil then return nil, "none" end
        end
        local root = xf:call("get_Position")
        local low
        for _, j in ipairs(G.joints) do
            local y = j:call("get_Position").y - root.y
            if type(y) == "number" and y == y and (low == nil or y < low) then low = y end
        end
        return low, G.set
    end

    function G.sole()
        return G.set == "feet" and G.SOLE_FEET or G.SOLE_TOES
    end

    -- Every frame the friend's body is placed (from CFG.body.crouch_lift): cr is 0 standing .. 1 crouched. Returns the lift (m) that is wanted now.
    function G.update(xf, cr, now)
        if not G.on or not xf then G.need, G.lift, G.why = 0, 0, G.on and "no body" or "switched off" return 0 end
        if now - G.at < 0.004 then return G.lift end -- already read this frame (the report asks too)
        local dt = math.max(0.001, math.min(0.1, now - G.at))
        G.at = now
        local ok, low, set = pcall(G.read, xf)
        if not ok then
            G.failures = G.failures + 1
            G.last_err = tostring(low):sub(1, 90)
            G.xf, G.joints = nil, nil -- the joints may be gone with the old mesh: look them up again
            G.need, G.why = 0, "the feet could not be read (" .. G.last_err .. ")"
            G.lift = G.lift + (0 - G.lift) * (1 - math.exp(-G.SMOOTH * dt))
            return G.lift
        end
        if low == nil then
            G.need, G.why = 0, "the body has no foot joints (yet)"
            G.lift = G.lift + (0 - G.lift) * (1 - math.exp(-G.SMOOTH * dt))
            return G.lift
        end
        G.reads, G.low = G.reads + 1, low
        local need = 0
        if cr >= G.CR_MIN then
            local ref = G.ref or G.sole()
            need = math.max(G.MAX_DOWN, math.min(G.MAX_UP, ref - low))
            G.why = string.format("crouched: lowest %s %.2f m above its place, %.2f m where it stood: lifting %.2f m", set, low, ref, need)
            if not G.crouch_logged and cr > 0.6 then
                G.crouch_logged = true
                G.notes = G.notes + 1
                pcall(CFG.body.note, string.format("Friend crouch: its lowest %s is %.2f m above the body's origin (%.2f m when it stood%s): the body is stood up %.2f m so its feet are on the floor",
                    set, low, ref, G.ref and "" or ", the default: no standing reading yet", need), true)
            end
        else
            G.crouch_logged = false
            G.why = "standing: its feet are read for the place of the floor"
            if now - G.ring_at >= G.RING_EVERY then -- a standing reading: what the lowest toe is when it is on the floor (walking too: the foot that is down)
                G.ring_at = now
                G.ring[#G.ring + 1] = low
                if #G.ring > G.RING_N then table.remove(G.ring, 1) end
                G.standing_samples = G.standing_samples + 1
                G.ref = median(G.ring)
            end
        end
        G.need = need
        G.lift = G.lift + (need - G.lift) * (1 - math.exp(-G.SMOOTH * dt))
        return G.lift
    end

    function G.report()
        local function r(v) return v and math.floor(v * 100 + 0.5) / 100 or nil end
        return { on = G.on, joints = G.set, lowest_above_origin_m = r(G.low), standing_value_m = r(G.ref), wanted_lift_m = r(G.need), lift_m = r(G.lift),
            readings = G.reads, standing_readings = G.standing_samples, failures = G.failures, last_error = G.last_err, now = G.why }
    end
end

function CFG.friend.load()
    local F = CFG.friend
    if F.loaded then return end
    F.loaded = true
    local ok, d = pcall(FILES.read, "friend")
    if not ok or type(d) ~= "table" or type(d.inventory) ~= "table" then return end
    for id, n in pairs(d.inventory) do
        if type(id) == "string" and id:match("^[%w_]+$") and #id <= 48 and tonumber(n) and tonumber(n) >= 1 and tonumber(n) <= 9999 then F.inv[id] = math.floor(tonumber(n)) end
    end
end

function CFG.friend.save()
    local F = CFG.friend
    local ok, err = pcall(json.dump_file, FILES.path("friend"), { build = CFG.BUILD,
        about = "re7mp: what Ethan's friend carries (items you gave it: weapons and ammo it shoots with, healing items it uses). They left your inventory when you gave them.", inventory = F.inv })
    if ok then F.saves = F.saves + 1 else F.save_errors, F.last_error = F.save_errors + 1, tostring(err):sub(1, 100) end
end

-- Is this item a weapon or ammo (shared with the friend)? true and the kind's name, or false (and the name, when it could be read).
-- A kind that can't be read is NOT refused: the friend simply carries it.
function CFG.friend.shared_kind(id)
    local n = items.cat_cache[id]
    if n == nil then
        local list = inventory_items()
        if list then
            for _, e in ipairs(list) do
                if e.id == id and e.item ~= nil then n = items.category_of(e.item, id) break end
            end
        end
    end
    if n ~= nil and CFG.friend.SHARED[n] then return true, items.category_name(n) end
    return false, n ~= nil and items.category_name(n) or nil
end

-- A gift of `id`: should it be refused because it is shared? Returns true and the words for the screen.
function CFG.friend.refuse_gift(id)
    local F = CFG.friend
    local ok, shared, kind = pcall(F.shared_kind, id)
    if not ok then F.refused_unread = F.refused_unread + 1 return false end
    if not shared then return false end
    F.refused_shared, F.last_refused = F.refused_shared + 1, string.format("%s (%s)", id, tostring(kind))
    return true, string.format("%s is %s: weapons and ammo are shared with %s, which uses yours, so there is nothing to give. You keep it", id, tostring(kind), F.NAME)
end

-- The friend confirmed a gift and it left your inventory: it is in the friend's inventory now.
function CFG.friend.take(id, n)
    local F = CFG.friend
    F.load()
    local kinds = 0
    for _ in pairs(F.inv) do kinds = kinds + 1 end
    if F.inv[id] == nil and kinds >= F.MAX_KINDS then F.last = string.format("%s x%d: the friend's list is full (%d kinds)", id, n, F.MAX_KINDS) return false end
    F.inv[id] = (F.inv[id] or 0) + n
    F.taken = F.taken + n
    F.last = string.format("took %s x%d (now %d)", id, n, F.inv[id])
    F.save()
    return true
end

-- (13.69) GIVING HIM THINGS WITHOUT F7 (gone since 13.34).
-- AMMO AND HEALING ITEMS: discard them in the inventory within GIVE_M metres of him and he takes them instead of the ground (called from the discard code in re7mp.lua). Everything else you
-- discard lies on the ground as before, so nothing he has no use for disappears into him. Returns true when he took it.
CFG.friend.GIVE_M = 3.0
function CFG.friend.catch(id, n, now)
    local F = CFG.friend
    if not peer_present(now) then return false end
    local ok, useful = pcall(function() return F.fight.ammo_family(id) ~= nil or F.ai.heal_pct(id) ~= nil end)
    if not ok or not useful then return false end
    local d = H.remote_distance()
    if d == nil or d > F.GIVE_M then return false end
    if not F.take(id, n) then return false end
    chat_add(F.NAME, string.format("Thanks, I'll take the %s x%d.", id, n))
    say(string.format("friend: he took the discarded %s x%d (%.1f m away)", id, n, d))
    return true
end

-- GIVING BACK (his menu): it goes on the ground at your feet and leaves his list only when it really lies there (gave_back, called from re7mp.lua). At most BACK_MAX at a time, about one stack.
CFG.friend.BACK_MAX = 30
function CFG.friend.give_back(id)
    local F, give = CFG.friend, api.give
    local n = math.min(F.inv[id] or 0, F.BACK_MAX)
    if n < 1 or not F.present() or give.pending_drop then return false end
    give.pending_drop = { id = id, n = n, at = os.clock(), back = true }
    return true
end
function CFG.friend.gave_back(id, n)
    local F = CFG.friend
    F.inv[id] = (F.inv[id] or 0) - n
    if F.inv[id] <= 0 then F.inv[id] = nil end
    F.last = string.format("gave back %s x%d", id, n)
    F.save()
end

-- GUNS: a gun you pick up is unlocked for him (13.70, the owner: "when you pick up a gun then ethans friend unlocks it and you can give it ammo to defend you"): he gets his own, you keep yours. A gun cannot lie on the ground (give.DROP_CATEGORIES), so one that was given away
-- could never come back, and taking a whole entry out of the bag is the call that has crashed the game. He still needs ammo from you.
CFG.friend.guns = { on = true, EVERY = 5.0, at = -10, copied = 0 }
function CFG.friend.guns.update(now)
    local F, C = CFG.friend, CFG.friend.guns
    if not C.on or now - C.at < C.EVERY or not F.present() or not peer_present(now) or (CFG.busy and CFG.busy.busy) then return end
    C.at = now
    F.load()
    for _, e in ipairs(inventory_items() or {}) do
        local id = e.id
        if type(id) == "string" and not F.inv[id] and F.fight.is_gun(id) and F.fight.weapon_family(id) ~= "other" and F.take(id, 1) then
            C.copied = C.copied + 1
            F.fight.tell(string.format("%s unlocked for me too. Discard ammo for it next to me and I'll cover you.", id))
        end
    end
end

function CFG.friend.report()
    local F = CFG.friend
    F.load()
    local list = {}
    for id, n in pairs(F.inv) do list[#list + 1] = { id = id, count = n } end
    table.sort(list, function(a, b) return a.id < b.id end)
    local okh, helps = pcall(function() return F.ai and F.ai.report() or nil end)
    if not okh then helps = { error = tostring(helps):sub(1, 120) } end
    local okb, body = pcall(function() return F.body and F.body.report() or nil end)
    if not okb then body = { error = tostring(body):sub(1, 120) } end
    local okf, fights = pcall(function() return F.fight and F.fight.report() or nil end)
    if not okf then fights = { error = tostring(fights):sub(1, 120) } end
    local okv, after_over = pcall(function() return F.over and F.over.report() or nil end)
    if not okv then after_over = { error = tostring(after_over):sub(1, 120) } end
    return { name = F.NAME, is_here_now = F.present(), about = "the friend is not a network player; everything it carries is listed here (10.8: its own weapons and ammo too; nothing is shared with you)",
        fights = fights, -- (10.8) its shooting, its ammo, its health and what it did about it
        after_game_over = after_over, -- (10.9) it gets up at full health and is put next to you once the reload after a game over has finished
        walks = F.walk.report(), -- (13.121)
        body = body, -- (10.7) what its body does for itself: block, facing, the height it stands at, the trail it reads it from
        guns_copied = F.guns.copied, copies_your_guns = F.guns.on, takes_discards_within_m = F.GIVE_M, -- (13.69)
        helps = helps, -- (10.6) revive and heal: the switches, the threshold, what it is doing, the healing items it carries, what it did
        carries = list, items_taken = F.taken, gifts_refused_as_shared = F.refused_shared, last_refused = F.last_refused, gifts_with_unreadable_kind = F.refused_unread,
        last = F.last, file_saves = F.saves, file_errors = F.save_errors, last_error = F.last_error }
end


-- (10.6) THE FRIEND HELPS: the first part of Ethan's friend's brain. It runs only while the friend is the other player (CFG.friend.present()),
-- never for a real player. re7mp.exe keeps the friend walking after you and stopping 2 m away (10.26: or staying put, when you press F5; there is no "Beside you" any more),
-- so it is normally inside the revive distance (3 m) already; this part decides what it does for you from there:
--   * REVIVE: you are down and it has been within the revive distance for the revive time (3 s, the same two sliders as F8) -> you get up with the
--     usual "health after being revived". No item is used (the wait is the price, as with F8), and it shows its use pose while it works on you.
--   * HEAL: your health is at or below `below` percent (default 40) for a moment (REACT_SECS), it is within the revive distance and it carries a
--     healing item -> it uses one on you: the use takes USE_SECS (its heal pose shows), then the item leaves ITS inventory (re7mp/friend.json)
--     and your health goes up by that item's share of your maximum. Stopped (nothing spent) if you walk out of its reach, go down, or your
--     health is up already. It picks the WEAKEST item that lifts you back over the threshold, else the strongest it has.
-- How much an item gives back (percent of your maximum health) is an estimate from RE7 guides: Herb about 1/4, First Aid Med about 1/3, Strong
-- First Aid Med everything. Nothing here touches the game's own inventory: the items are the friend's own, kept by this script.
CFG.friend.ai = {
    on = true, revive = true, heal = true, below = 40,
    USE_SECS = 2.4,     -- the time its use takes (the script shows a remote player's heal pose for 2.4 s too)
    REACT_SECS = 1.2,   -- your health has to stay low this long before it starts (a single bite does not make it dig for a Herb)
    COOLDOWN = 3.0,     -- after a heal: no new one for this long
    HEAL_PCT = { herb = 25, med = 33, strong = 100 },
    reviving = nil, using = nil, low_since = nil, last_heal_at = -100, no_item_told = false,
    stats = { revives = 0, revives_stopped = 0, heals = 0, heals_stopped = 0, no_item = 0 },
    last = "nothing yet", last_heal = nil, status = "waiting",
}

do
    local A = CFG.friend.ai

    function A.note(text)
        A.last = text
        H.note("Ethan's friend: " .. text)
    end

    -- How much of your maximum health an item gives back (percent), or nil when it is not a healing item. The game's own category wins when this
    -- script has seen the item (category 3 = heal; Chem Fluid is a material); an item never seen is judged by its name.
    function A.heal_pct(id)
        if type(id) ~= "string" then return nil end
        local n, low = items.cat_cache[id], id:lower()
        if n ~= nil and n ~= 3 then return nil end
        if n == nil and not (low:find("herb", 1, true) or low:find("remedy", 1, true) or low:find("firstaid", 1, true) or low:find("first_aid", 1, true)
            or low:find("medic", 1, true)) then return nil end
        if low:find("strong", 1, true) then return A.HEAL_PCT.strong end
        if low:find("herb", 1, true) and not low:find("chem", 1, true) and not low:find("mix", 1, true) then return A.HEAL_PCT.herb end
        return A.HEAL_PCT.med
    end

    -- The healing items it carries: { { id, pct, count }, ... } weakest first.
    function A.carried_heals()
        local F, list = CFG.friend, {}
        F.load()
        for id, n in pairs(F.inv) do
            local p = n >= 1 and A.heal_pct(id) or nil
            if p then list[#list + 1] = { id = id, pct = p, count = n } end
        end
        table.sort(list, function(a, b) if a.pct ~= b.pct then return a.pct < b.pct end return a.id < b.id end)
        return list
    end

    -- Which one would it use at this health (percent)? The weakest that lifts you back over the threshold, else the strongest.
    function A.pick_item(health_pct)
        local list = A.carried_heals()
        if #list == 0 then return nil end
        for _, e in ipairs(list) do
            if health_pct + e.pct > A.below then return e end
        end
        return list[#list]
    end

    function A.stop_all()
        A.reviving, A.using, A.low_since = nil, nil, nil
    end

    -- The end of a use: the health goes up first; only when the game took it does the item leave the friend's inventory.
    function A.finish_heal(u, now)
        local F = CFG.friend
        A.using = nil
        if (F.inv[u.id] or 0) < 1 then
            A.stats.heals_stopped = A.stats.heals_stopped + 1
            A.note("it no longer carries a " .. u.id .. ": nothing used")
            return
        end
        local hp, mx = pstat.hp, pstat.max or pstat.seen_max
        if type(hp) ~= "number" or type(mx) ~= "number" or mx <= 0 then return end
        local target = math.min(mx, hp + mx * u.pct / 100)
        if not H.write_health(target) then
            A.stats.heals_stopped = A.stats.heals_stopped + 1
            A.note("the game would not take the new health: the " .. u.id .. " is not used up")
            return
        end
        F.inv[u.id] = F.inv[u.id] - 1
        if F.inv[u.id] <= 0 then F.inv[u.id] = nil end
        F.save()
        A.stats.heals = A.stats.heals + 1
        A.last_heal_at = now
        A.last_heal = { item = u.id, from = math.floor(hp), to = math.floor(target), left = F.inv[u.id] or 0, at = math.floor(now * 10) / 10 }
        A.note(string.format("used a %s on you: health %.0f -> %.0f of %.0f (it has %d left)", u.id, hp, target, mx, F.inv[u.id] or 0))
        chat_add("Health", string.format("%s used a %s on you.", F.NAME, u.id))
    end

    -- Every frame (from pstat.update): what it is doing for you right now.
    function A.tick(now)
        local F = CFG.friend
        if not A.on or not F.present() or not peer_present(now) then
            if A.reviving or A.using then A.stop_all() end
            A.status = A.on and "it is not here" or "switched off"
            return
        end
        local r = pstat.remote
        if r and r.downed and now - r.at < 10 then -- it is down itself (the panel's test button): it can't help
            A.stop_all()
            A.status = "it is down itself"
            return
        end
        local d = H.remote_distance()
        local near = d ~= nil and d <= pstat.revive_radius
        if pstat.downed then
            A.using, A.low_since = nil, nil
            if not A.revive then A.status = "revive is switched off" return end
            if not near then
                if A.reviving then
                    A.reviving = nil
                    A.stats.revives_stopped = A.stats.revives_stopped + 1
                    A.note(string.format("stopped helping you up: it is %s away (it has to stay within %.0f m)", d and string.format("%.1f m", d) or "somewhere", pstat.revive_radius))
                end
                A.status = string.format("you are down and it is %s away", d and string.format("%.1f m", d) or "somewhere")
                return
            end
            if not A.reviving then
                A.reviving = { since = now }
                A.note(string.format("is helping you up: it stays within %.0f m for %.0f s", pstat.revive_radius, pstat.revive_hold))
            end
            state.remote_heal_until = now + 0.3 -- its use pose shows while it works on you
            A.status = string.format("helping you up %.1f / %.0f s", math.min(now - A.reviving.since, pstat.revive_hold), pstat.revive_hold)
            if now - A.reviving.since >= pstat.revive_hold then
                A.reviving = nil
                A.stats.revives = A.stats.revives + 1
                chat_add("Health", F.NAME .. " helped you up.")
                H.get_up(string.format("%s helped you up, %.1f m away, no item used", F.NAME, d))
                A.last = string.format("helped you up (%.1f m away)", d)
            end
            return
        end
        A.reviving = nil
        local hp, mx = pstat.hp, pstat.max or pstat.seen_max
        if not A.heal then A.using, A.low_since = nil, nil A.status = "heal is switched off" return end
        if type(hp) ~= "number" or type(mx) ~= "number" or mx <= 0 then
            A.using, A.low_since = nil, nil
            A.status = "your health is not readable yet"
            return
        end
        local pct = hp / mx * 100
        local low = pct <= A.below and hp > 0.5
        if not low then A.no_item_told = false end
        if A.using then
            local u, why = A.using, nil
            if not near then why = string.format("you are out of its reach (%s)", d and string.format("%.1f m", d) or "no position")
            elseif not low then why = "your health is up already" end
            if why then
                A.using = nil
                A.stats.heals_stopped = A.stats.heals_stopped + 1
                A.note(string.format("stopped using the %s: %s (nothing spent)", u.id, why))
                return
            end
            state.remote_heal_until = now + 0.3
            A.status = string.format("using a %s on you %.1f / %.1f s", u.id, math.min(now - u.since, A.USE_SECS), A.USE_SECS)
            if now - u.since >= A.USE_SECS then A.finish_heal(u, now) end
            return
        end
        if not low then
            A.low_since = nil
            A.status = string.format("your health is %.0f%% (it helps at %d%% or less)", pct, A.below)
            return
        end
        if not near then
            A.low_since = nil
            A.status = string.format("your health is %.0f%% but it is %s away (it has to be within %.0f m)", pct, d and string.format("%.1f m", d) or "somewhere", pstat.revive_radius)
            return
        end
        A.low_since = A.low_since or now
        if now - A.last_heal_at < A.COOLDOWN then
            A.status = "it has just used one on you"
            return
        end
        if now - A.low_since < A.REACT_SECS then
            A.status = string.format("your health is %.0f%%: it is about to help", pct)
            return
        end
        local e = A.pick_item(pct)
        if e then
            A.using = { id = e.id, pct = e.pct, since = now }
            A.note(string.format("is using a %s on you (your health %.0f%%, it gives %d%%, %.1f s)", e.id, pct, e.pct, A.USE_SECS))
        else
            A.status = string.format("your health is %.0f%% and it carries no healing item", pct)
            if not A.no_item_told then
                A.no_item_told = true
                A.stats.no_item = A.stats.no_item + 1
                A.note(string.format("your health is %.0f%% but it carries no healing item: discard a Herb or First Aid Med next to it", pct))
                chat_add("Health", F.NAME .. " has nothing to heal you with. Discard a Herb or First Aid Med next to it.")
            end
        end
    end

    function A.report()
        local carried = {}
        for _, e in ipairs(A.carried_heals()) do carried[#carried + 1] = { id = e.id, gives_percent = e.pct, count = e.count } end
        local d = H.remote_distance()
        return { on = A.on, revive = A.revive, heal = A.heal, heals_you_at_percent_or_less = A.below, status = A.status, last = A.last,
            distance_m = d and math.floor(d * 10) / 10 or nil, reach_m = pstat.revive_radius, revive_seconds = pstat.revive_hold,
            helping_you_up = A.reviving ~= nil, using_item = A.using and A.using.id or nil, healing_items = carried,
            percent_given = { herb = A.HEAL_PCT.herb, first_aid_med = A.HEAL_PCT.med, strong_first_aid_med = A.HEAL_PCT.strong },
            use_seconds = A.USE_SECS, react_seconds = A.REACT_SECS, cooldown_seconds = A.COOLDOWN,
            revived_you = A.stats.revives, revive_stopped = A.stats.revives_stopped, healed_you = A.stats.heals, heal_stopped = A.stats.heals_stopped,
            low_health_without_item = A.stats.no_item, last_heal = A.last_heal }
    end
end

-- (10.7) ETHAN'S FRIEND ACTS FOR ITSELF (the "Ethan's friend does" choice "Acts for itself", the default now; "Copies me" is still there). re7mp.exe only
-- moves the friend (it walks after you); everything the body shows comes from here:
--   * POSE: the flags the exe copies from you (crouch, gun, block ...) are dropped. The friend blocks when an enemy is close to it, shows the heal pose
--     while it helps you (CFG.friend.ai), and otherwise walks, runs or stands by how fast it really moves. Your clips are no longer fed to its body.
--   * FACING: the way it LAST MOVED (it kept your camera's direction before, so the model looked outwards all the time); at a block it faces the enemy.
--   * HEIGHT: it stands where YOU stood. The exe puts it at your height, so on stairs or any step it hung in the air. The script keeps a trail of the
--     places you walked (a point every 0.25 m, the floor under the camera) and takes the friend's height from the nearest point of that trail, the way the other
--     co-op mod keeps its bot on real ground (no ray casts: they are not reliable in this game). Nothing is read from the game for it.
CFG.friend.body = {
    TRAIL_MAX = 500, STEP = 0.25, NEAR = 2.0, FAR = 6.0,   -- the trail: a point every STEP metres (500 = 125 m of path); look within NEAR m, else the nearest within FAR m
    BLOCK_DIST = 1.0, BLOCK_MIN = 0.5, BLOCK_MAX = 5.0, BLOCK_GAP = 0.4, THREAT_EVERY = 0.25, -- (10.9) it blocks only when an enemy is within 1 m (was 5 m); lets go at BLOCK_DIST + BLOCK_GAP
    LET_GO_SECS = 1.0, OVERLAY_EVERY = 1.5,
    GUARD_PAIR = "0_2300_guard.0", HEAL_PAIR = "0_2790_heal.0", -- Hands_Guard_Loop and Hands_Recovery of Ethan's bank
    roots = {}, scan_at = -10, scans = 0, trail = {}, trail_n = 0, heading = nil, last_target = nil, ground = nil, adjusted = 0, from_trail = 0, from_player = 0, resets = 0,
    threat = nil, threat_at = -10, blocking = false, block_seen_at = -10, blocks = 0, enemies_seen = 0, enemy_note = "no enemy read yet",
    overlay_key = "none", overlay_at = -10, overlay_fed = 0, last_ground_note = nil,
}

do
    local B = CFG.friend.body

    function B.own_on()
        return CFG.friend.present() and CFG.who ~= nil and CFG.who.bot_act == "own"
    end

    -- (10.10) "I dont think its telling the ground height below it very well": the trail took the floor as the camera height minus a GUESS (1.6 m standing, 0.5 m less crouched), so a
    -- crouched stretch of the path was 0.2 m off (the real camera drop is about 0.7 m) and a jump, a landing or the camera bob moved the floor with it. Now the floor under me is read
    -- from my OWN player object (the object manager's PlayerObj: its position is where its feet are). A reading is used only when the camera is a believable height above it (standing
    -- 1.3 to 1.9 m, crouched 0.7 to 1.7 m): an object whose origin is not at the feet cannot slip in, and the guess is used for that point as before.
    B.root = { on = true, at = -10, y = nil, reads = 0, used = 0, rejected = 0, failures = 0, last_error = nil, last_off = nil, standing_off = nil, crouched_off = nil, LO = { 1.3, 0.7 }, HI = { 1.9, 1.7 } }
    function B.player_floor(cam_y, crouching)
        local R = B.root
        if not R.on or type(cam_y) ~= "number" then return nil end
        local now = os.clock()
        if R.y == nil or now - R.at >= 0.1 then
            R.at = now
            local ok, y = pcall(function()
                local om = sdk.get_managed_singleton("app.ObjectManager")
                local p = om and om:get_field("PlayerObj")
                if p == nil then return nil end
                local xf = p:call("get_Transform")
                local v = xf and xf:call("get_Position")
                if v then R.x, R.z = tonumber(v.x), tonumber(v.z) end -- (13.121)
                return v and tonumber(v.y)
            end)
            if not ok then
                R.failures, R.last_error, R.y = R.failures + 1, tostring(y):sub(1, 100), nil
                return nil
            end
            R.y = y
            if y ~= nil then R.reads = R.reads + 1 end
        end
        if R.y == nil then return nil end
        local off = cam_y - R.y
        R.last_off = off
        local k = crouching and 2 or 1
        if off < R.LO[k] or off > R.HI[k] then R.rejected = R.rejected + 1 return nil end
        if crouching then R.crouched_off = off else R.standing_off = off end
        R.used = R.used + 1
        return R.y
    end

    -- A point of the trail: where the floor was under my camera. Only while the friend is here.
    function B.note_player(pos, crouching)
        if not CFG.friend.present() or type(pos) ~= "table" then return end
        local fy = B.player_floor(pos.y, crouching) or (pos.y - (CFG.EYE_HEIGHT - CFG.CROUCH_DROP * (crouching and 1 or 0)))
        local T, n = B.trail, #B.trail
        local last = T[n]
        if B.root.y ~= nil and B.root.x and CFG.friend.walk.on then -- (13.121) he walks on these points: a scene's camera, away from you, is no place you walked
            if (pos.x - B.root.x) ^ 2 + (pos.z - B.root.z) ^ 2 > 2.25 then B.camera_away = (B.camera_away or 0) + 1 return end
        end
        local jump = nil
        if last then
            local dx, dz = pos.x - last.x, pos.z - last.z
            if dx * dx + dz * dz > CFG.friend.walk.JUMP_M ^ 2 then jump = true end
            if dx * dx + dz * dz < B.STEP * B.STEP and math.abs(fy - last.y) < 0.12 then return end
            if dx * dx + dz * dz > 400 then -- a jump of 20 m (a load, a teleport): the old path is not this place any more
                B.trail, B.resets, n = {}, B.resets + 1, 0
                T = B.trail
            end
        end
        B.serial = (B.serial or 0) + 1
        T[n + 1] = { x = pos.x, z = pos.z, y = fy, s = B.serial, t = os.clock(), jump = jump }
        if n + 1 > B.TRAIL_MAX then table.remove(T, 1) end
        B.trail_n = B.trail_n + 1
    end

    -- The floor height for the friend at (x, z): the nearest crumb within NEAR m (nearest in height to where it stood when several floors overlap), else the
    -- nearest within FAR m, else the floor under me now. Returns the height and where it came from.
    function B.ground_y(x, z, cur)
        local T = B.trail
        local best, bs, near_any, nd = nil, 1e9, nil, 1e9
        for i = #T, math.max(1, #T - B.TRAIL_MAX), -1 do
            local c = T[i]
            local dx, dz = c.x - x, c.z - z
            local d2 = dx * dx + dz * dz
            if d2 <= B.NEAR * B.NEAR then
                local dy = cur and (c.y - cur) or 0
                local score = d2 + 0.25 * dy * dy
                if score < bs then best, bs = c, score end
            end
            if d2 < nd then near_any, nd = c, d2 end
        end
        if best then return best.y, "trail" end
        if near_any and nd <= B.FAR * B.FAR then return near_any.y, "trail (far)" end
        return nil, "player"
    end

    -- Every new position of the friend from the exe (read_remote): its height from the trail, and the way it moved.
    function B.adjust(target, now)
        local lp = state.local_pos
        local W = CFG.friend.walk
        local walked = false
        if W.on then -- (13.121) his place comes from your path; if that fails, the exe's place as before
            local ok, res = pcall(W.step, target, now)
            walked = ok and res == true
            if not ok then W.n.errors, W.last_error, W.p = W.n.errors + 1, tostring(res):sub(1, 160), nil end
        end
        local fy, how
        if walked then fy, how = W.p.y, "trail" else fy, how = B.ground_y(target.x, target.z, B.ground) end
        if fy == nil and lp then
            local cr = (state.local_pose and state.local_pose.crouch) and true or false
            fy = B.player_floor(lp.y, cr) or (lp.y - (CFG.EYE_HEIGHT - CFG.CROUCH_DROP * (cr and 1 or 0)))
        end
        if fy ~= nil then
            B.ground = fy
            target.y = fy + CFG.EYE_HEIGHT
            B.adjusted = B.adjusted + 1
            if how == "trail" or how == "trail (far)" then B.from_trail = B.from_trail + 1 else B.from_player = B.from_player + 1 end
        end
        local lt = B.last_target
        if lt and not walked then
            local dx, dz = target.x - lt.x, target.z - lt.z
            local len = math.sqrt(dx * dx + dz * dz)
            if len >= 0.015 and len < CFG.TELEPORT_DISTANCE then B.heading = { dx / len, dz / len } end
        end
        B.last_target = { x = target.x, z = target.z }
    end

    -- (13.121) every frame: his own walk. true = the place in pos is exact for this frame
    function B.each_frame(pos, now, dt)
        local W = CFG.friend.walk
        local ok, res = pcall(W.frame, pos, now, dt)
        if ok then return res end
        W.n.errors, W.last_error, W.p = W.n.errors + 1, tostring(res):sub(1, 160), nil
        return false
    end

    -- Which way the body faces (x, z) or nil to leave it to the camera quaternion. At a block it faces the enemy it blocks.
    function B.facing(pos)
        if B.blocking and B.threat and pos then
            local dx, dz = B.threat.x - pos.x, B.threat.z - pos.z
            local len = math.sqrt(dx * dx + dz * dz)
            if len > 0.2 then return dx / len, dz / len end
        end
        local FT = CFG.friend.fight
        if FT and FT.aiming and FT.target and pos then -- (10.8) it faces what it shoots at
            local dx, dz = FT.target.x - pos.x, FT.target.z - pos.z
            local len = math.sqrt(dx * dx + dz * dz)
            if len > 0.2 then return dx / len, dz / len end
        end
        local foe = FT and FT.near_foe
        if foe and pos and CFG.friend.walk.go and CFG.friend.walk.go.back then -- (13.121) backing off he keeps his eyes on it
            local dx, dz = foe.x - pos.x, foe.z - pos.z
            local len = math.sqrt(dx * dx + dz * dz)
            if len > 0.2 then return dx / len, dz / len end
        end
        if B.heading then return B.heading[1], B.heading[2] end
        local lp = state.local_pos
        if lp and pos then
            local dx, dz = lp.x - pos.x, lp.z - pos.z
            local len = math.sqrt(dx * dx + dz * dz)
            if len > 0.2 then return dx / len, dz / len end
        end
        return nil
    end

    -- The pose bits of the friend's flags: yours are dropped, its own are added (the ready bits and the rest stay).
    function B.own_flags(f, now)
        local low = f % 64
        local high = f - (f % 16384) -- (10.12: bit 13 is "running", the friend's own)
        local out = low + high
        if B.blocking then out = out + CFG.POSE_GUARD end
        -- (10.8) it crouches when you crouch (so you can both hide from the same thing, though it does not know it is hiding)
        if state.local_pose and state.local_pose.crouch then out = out + CFG.POSE_CROUCH end
        -- (10.8) the fighting friend: a gun in hand while it has a target, aiming at it, and the shot pose for a moment after each shot
        local FT = CFG.friend.fight
        if FT and FT.drawn then
            out = out + CFG.POSE_GUN
            if FT.aiming then out = out + CFG.POSE_AIM end
            if now < FT.shot_until then out = out + CFG.POSE_SHOOT end
        end
        return out
    end

    -- The nearest live enemy to the friend: { name, x, y, z, dist } or nil. The list is the enemy sync's (enemy.roots, scanned once a second); with no
    -- enemy sync running the friend scans for itself on the same timer. Only enemies that are close are looked at closely: the ones the game parks
    -- (not started, no animation, at the origin, no Status component) and the dead do not count.
    -- The list of enemies to look at: the enemy sync's, or (when that is not scanning) one the friend keeps itself, scanned once a second.
    function B.enemy_list(now)
        local list = enemy.roots
        if not (now - enemy.last_scan < 2.0) then
            if now - B.scan_at >= 1.0 then
                B.scan_at = now
                local ok, roots = pcall(find_enemy_roots, B.roots)
                if ok then B.roots, B.scans = roots, B.scans + 1 end
            end
            list = B.roots
        end
        return list or {}
    end

    -- Is this enemy alive and playing (not parked by the game, not dead)? p is its position.
    function B.is_live(e, p)
        pcall(read_health, e) -- (finds its Status component the first time)
        local okm, _, motion = pcall(read_motion, e)
        local okf, inactive = pcall(inactive_flags, e, okm and motion or 0, p)
        local okd, dead = pcall(enemy_is_dead, e)
        return okf and inactive == 0 and not (okd and dead)
    end

    function B.nearest_enemy(now)
        local r = state.remote
        if not (r and r.pos) then return nil end
        local list = B.enemy_list(now)
        local gy = B.ground or (r.pos.y - CFG.EYE_HEIGHT)
        local best, bd, n = nil, 1e9, 0
        for _, e in ipairs(list or {}) do
            local okp, p = pcall(function() return e.xf:call("get_Position") end)
            if okp and p ~= nil and finite(p.x) and finite(p.y) and finite(p.z) then
                local dx, dz = p.x - r.pos.x, p.z - r.pos.z
                local d = math.sqrt(dx * dx + dz * dz)
                if d <= B.BLOCK_DIST + B.BLOCK_GAP + 0.5 and math.abs(p.y - gy) < 3.5 then
                    if B.is_live(e, p) then
                        n = n + 1
                        if d < bd then best, bd = { name = e.name, x = p.x, y = p.y, z = p.z, dist = d }, d end
                    end
                end
            end
        end
        B.enemies_seen = n
        return best
    end

    local function feed(key, now)
        local M = CFG.mbank
        if key == B.overlay_key and now - B.overlay_at < B.OVERLAY_EVERY then return end
        B.overlay_key, B.overlay_at = key, now
        B.overlay_fed = B.overlay_fed + 1
        pcall(M.on_remote_overlay, key == "none" and "0_0_none" or key, now)
    end

    -- Every frame (from pstat.update, after the helper): look for enemies four times a second, block while one is close, and tell the body what to play.
    function B.update(now)
        if not B.own_on() or not peer_present(now) then
            B.blocking, B.threat = false, nil
            B.enemy_note = "the friend is not acting for itself"
            return
        end
        if now - B.threat_at >= B.THREAT_EVERY then
            B.threat_at = now
            local ok, e = pcall(B.nearest_enemy, now)
            B.threat = ok and e or nil
            if not ok then B.enemy_note = "enemy read failed: " .. tostring(e):sub(1, 80) end
            if B.threat then
                B.block_seen_at = now
                B.enemy_note = string.format("nearest enemy %s, %.1f m from it", tostring(B.threat.name), B.threat.dist)
            elseif ok then
                B.enemy_note = string.format("no live enemy near it (%d read)", B.enemies_seen)
            end
        end
        -- (10.9) how long its body takes to get down after you crouch (the debug file says it: "it takes a second")
        do
            local lc = state.local_pose and state.local_pose.crouch == true
            if lc ~= B.cr_want then B.cr_want, B.cr_since, B.cr_lag = lc, now, nil end
            local pc = (state.pose and state.pose.crouch) or 0
            if B.cr_since and B.cr_lag == nil and ((lc and pc >= 0.9) or (not lc and pc <= 0.1)) then B.cr_lag = now - B.cr_since end
        end
        local A = CFG.friend.ai
        local FT = CFG.friend.fight
        local busy = (A and (A.using ~= nil or A.reviving ~= nil)) or (FT and FT.healing ~= nil) or false
        local r = pstat.remote
        local down = r and r.downed and now - r.at < 10
        local t = B.threat
        local want = false
        -- (10.8) with a gun and ammo it shoots instead of blocking; it blocks when it cannot shoot (no gun, no ammo, reloading)
        local shooting = FT and FT.aiming and FT.can_shoot
        if not busy and not down and not shooting and t then
            want = t.dist <= (B.blocking and (B.BLOCK_DIST + B.BLOCK_GAP) or B.BLOCK_DIST)
        end
        if want then
            if not B.blocking then
                B.blocking, B.blocks = true, B.blocks + 1
                say(string.format("health: Ethan's friend blocks: %s is %.1f m from it", tostring(t.name), t.dist))
            end
        elseif B.blocking and now - B.block_seen_at >= B.LET_GO_SECS or (B.blocking and (busy or down or shooting)) then
            B.blocking = false
            say("health: Ethan's friend lowers its guard")
        end
        -- its clips: the heal while it helps you, the block while it blocks (the receiving side plays them or, with no such clip, its recorded clips)
        local key = "none"
        if busy then key = B.HEAL_PAIR elseif B.blocking then key = B.GUARD_PAIR end
        feed(key, now)
    end

    function B.report()
        return { acting_for_itself = B.own_on(), blocking = B.blocking, blocks = B.blocks, nearest_enemy = B.threat and { name = B.threat.name, metres = math.floor(B.threat.dist * 10) / 10 } or nil,
            enemies = B.enemy_note, block_within_m = B.BLOCK_DIST, block_lets_go_at_m = B.BLOCK_DIST + B.BLOCK_GAP, enemy_scans = B.scans, trail_points = #B.trail, trail_points_written = B.trail_n, trail_resets = B.resets,
            heading = B.heading and { x = math.floor(B.heading[1] * 100) / 100, z = math.floor(B.heading[2] * 100) / 100 } or nil,
            crouch = { you_crouching = B.cr_want == true, body_down_after_s = B.cr_lag and math.floor(B.cr_lag * 100) / 100 or nil, body_lift_m = math.floor(CFG.body.crouch_lift() * 100) / 100, slider_m = CFG.friend.crouch_lift,
                feet = CFG.friend.ground.report(), camera_drop_seen_m = CFG.friend.ground.cam_drop and math.floor(CFG.friend.ground.cam_drop * 100 + 0.5) / 100 or nil },
            floor_y = B.ground and math.floor(B.ground * 100) / 100 or nil, heights_set = B.adjusted, from_trail = B.from_trail, from_my_floor = B.from_player,
            floor_under_me = { read_from_my_own_object = B.root.on, readings = B.root.reads, used_for_the_trail = B.root.used, rejected_as_unbelievable = B.root.rejected, failures = B.root.failures, last_error = B.root.last_error,
                camera_above_it_m_last = B.root.last_off and math.floor(B.root.last_off * 100 + 0.5) / 100 or nil, standing_m = B.root.standing_off and math.floor(B.root.standing_off * 100 + 0.5) / 100 or nil,
                crouched_m = B.root.crouched_off and math.floor(B.root.crouched_off * 100 + 0.5) / 100 or nil, believable_standing_m = B.root.LO[1] .. " to " .. B.root.HI[1], believable_crouched_m = B.root.LO[2] .. " to " .. B.root.HI[2] },
            overlay_now = B.overlay_key, overlay_sent = B.overlay_fed }
    end
end

----------------------------------------------------------------------------------------------
-- (13.121) HE WALKS WHERE YOU WALKED. The exe moves him in a straight line to you, through walls and furniture; the trail (B.trail) was used for his height only. Now his place is made here, from the
-- trail, and the exe's own place counts for one thing: when it jumps ("Move friend to me", a far teleport) he is put beside you.
--   * He goes from crumb to crumb and stops STOP m before you, by the way you took (up stairs and ladders too). Where your path comes back past him he takes the newer part.
--   * Walk into him and he steps aside; an enemy within BACK_M that comes for him or swings at him, or any there while he cannot shoot: he backs off, facing it (and shooting). Both only to a spot he can get to with floor under it.
--   * He moves every FRAME (W.frame), not with each message of the exe: those came about 8 times a second in the test copy and he went 24 cm at a time (the owner, 29 Dec: "he doesnt move smoothly, he jolts
--     forward"). His speed changes by ACCEL at most, follows yours, and he sets off only when you are START m further than he stops.
--   * F5 (stay put) and being down: he does not move.
-- Walls: CFG.aim.eye.blocked, the game's own sight check of an enemy (app.Collision.CollisionSystem.castRay, true = something solid between). nil = cannot tell: then he takes no step off the trail.
----------------------------------------------------------------------------------------------
CFG.friend.walk = {
    on = true, STOP = 2.0, SNAP_M = 45, JUMP_M = 2.5, ON_TRAIL = 0.45, MIN = 0.7, MAX = 5.0, GAIN = 1.2, START = 0.5, ACCEL = 6.0, v = 0, you_v = 0, vx = 0, vz = 0,
    ASIDE_M = 0.9, ASIDE_LEN = 1.2, ASIDE_V = 1.8, BACK_M = 2.5, BACK_LEN = 1.2, BACK_V = 2.2, DODGE_V = 3.4, BACK_FAR = 6.0,
    p = nil, aim = nil, go = nil, at = -10, state = "nothing yet", left = 0, last_error = nil,
    n = { snaps = 0, over_gaps = 0, asides = 0, backs = 0, cornered = 0, rejoins = 0, errors = 0 },
}
do
    local W, B = CFG.friend.walk, CFG.friend.body
    local function flat(a, b) return math.sqrt((a.x - b.x) ^ 2 + (a.z - b.z) ^ 2) end
    local function at(p, up) return { x = p.x, y = p.y + up, z = p.z } end

    -- true = solid between, false = clear, nil = cannot tell
    function W.blocked(o, q)
        local E = CFG.aim and CFG.aim.eye
        if not (E and E.blocked) then return nil end
        return E.blocked(o, q)
    end

    -- Can he step from p by len m that way? Clear at knee and chest, and floor there (the ray meets it, or you walked within 1 m of it at that height).
    function W.free(p, dx, dz, len)
        local q, far = { x = p.x + dx * len, y = p.y, z = p.z + dz * len }, { x = p.x + dx * (len + 0.3), y = p.y, z = p.z + dz * (len + 0.3) }
        if W.blocked(at(p, 0.5), at(far, 0.5)) ~= false or W.blocked(at(p, 1.3), at(far, 1.3)) ~= false then return nil end
        for i = #B.trail, 1, -1 do
            local c = B.trail[i]
            if math.abs(c.y - p.y) < 0.3 and flat(c, q) < 1.0 then return q end
        end
        if W.blocked(at(q, 1.0), at(q, -0.4)) == true then return q end
        return nil
    end

    -- The first of these ways (angles from dx, dz) that is free
    function W.way(p, dx, dz, len, angles, fits)
        for _, a in ipairs(angles) do
            local c, s = math.cos(math.rad(a)), math.sin(math.rad(a))
            local q = W.free(p, dx * c - dz * s, dx * s + dz * c, len)
            if q and (not fits or fits(q)) then return q end
        end
    end

    -- Beside you: on your path about STOP m back, else a free spot around you, else your own.
    function W.snap(why)
        local T = B.trail
        local you = T[#T]
        W.aim, W.go, W.v, W.vx, W.vz, W.walking, W.jumped = nil, nil, 0, 0, 0, false, true
        if not you then W.p = nil return end
        local spot, len = nil, 0
        for i = #T, 2, -1 do
            if T[i].jump then break end
            len = len + flat(T[i], T[i - 1])
            if len >= W.STOP then spot = T[i - 1] break end
        end
        spot = spot or W.way(you, 1, 0, 1.5, { 0, 45, 90, 135, 180, 225, 270, 315 }) or you
        W.p = { x = spot.x, y = spot.y, z = spot.z }
        W.n.snaps, W.last_snap = W.n.snaps + 1, why
        say("friend: put beside you (" .. why .. ")")
    end

    -- The crumb he goes to next (its place in the trail)
    function W.next_crumb()
        local T, p = B.trail, W.p
        for i = #T, 1, -1 do -- on the trail: the newest crumb here, so a loop of yours is left out
            if flat(T[i], p) <= W.ON_TRAIL and math.abs(T[i].y - p.y) < 0.5 then W.aim = nil return math.min(i + 1, #T) end
        end
        if W.aim then
            local i = W.aim.s - T[1].s + 1
            if T[i] == W.aim then return i end
        end
        W.n.rejoins = W.n.rejoins + 1 -- beside it (a step aside, a back-off): the newest crumb he has a clear way to, else the nearest
        local rays, near, nd = 0, nil, 1e9
        for i = #T, 1, -1 do
            local d = flat(T[i], p) + 2 * math.abs(T[i].y - p.y)
            if d < nd then near, nd = i, d end
            if d < 6 and rays < 8 and (#T - i) % 4 == 0 then
                rays = rays + 1
                if W.blocked(at(p, 0.5), at(T[i], 0.5)) == false and W.blocked(at(p, 1.3), at(T[i], 1.3)) == false then W.aim = T[i] return i end
            end
        end
        if nd > 8 then return nil end
        W.aim = T[near]
        return near
    end

    -- Where you are now: your own place (the last crumb is up to 0.25 m behind you), at the last crumb's height
    function W.you()
        local u, lp = B.trail[#B.trail], state.local_pos
        if u and lp and flat(u, lp) < 1.5 then return { x = lp.x, y = u.y, z = lp.z, t = u.t } end
        return u
    end

    -- his speed now: towards `want` by at most a * dt
    local function speed_to(want, a, dt)
        W.v = W.v + math.max(-a * dt, math.min(a * dt, want - W.v))
        return W.v
    end

    function W.follow(dt, now)
        local T, p = B.trail, W.p
        local you = W.you()
        local d = flat(p, you)
        -- (while you are on your way he goes on round the corner: by the straight line you were near for a moment there, and he stopped and set off again)
        if d <= (W.walking and (W.you_v > 0.5 and 1.2 or W.STOP) or W.STOP + W.START) and math.abs(p.y - you.y) < 1.0 then
            if now - (W.see_at or -10) > 0.3 then W.see_at, W.wall = now, W.blocked(at(p, 1.3), at(you, 1.3)) == true end
            if not W.wall and (not W.walking or d <= W.STOP) then W.state = "beside you" W.aim, W.left, W.walking = nil, d, false speed_to(0, 20, dt) return end
        end
        local i = W.next_crumb()
        if not i then W.snap("too far from your path") return end
        local left = flat(p, T[i]) + math.abs(p.y - T[i].y)
        for k = i, #T - 1 do left = left + flat(T[k], T[k + 1]) end
        left = left + flat(T[#T], you)
        W.left = left
        if left > W.SNAP_M then W.snap("too far behind") return end
        if left <= W.STOP + (W.walking and 0.03 or W.START) then W.state, W.walking = "beside you", false speed_to(0, 20, dt) return end
        W.state, W.walking = "walking after you", true
        local over = left - W.STOP
        local budget = math.min(over, speed_to(math.max(W.MIN, math.min(W.MAX, 0.9 * W.you_v + W.GAIN * over)), W.ACCEL, dt) * dt)
        while budget > 0 and i <= #T do
            local c = T[i]
            local len = math.sqrt(flat(p, c) ^ 2 + (c.y - p.y) ^ 2)
            if c.jump and flat(p, c) > W.JUMP_M then -- the game carried you over this gap: he cannot walk it
                p.x, p.y, p.z, W.n.over_gaps = c.x, c.y, c.z, W.n.over_gaps + 1
            elseif len <= budget then
                p.x, p.y, p.z, budget = c.x, c.y, c.z, budget - len
            else
                local k = budget / len
                p.x, p.y, p.z, budget = p.x + (c.x - p.x) * k, p.y + (c.y - p.y) * k, p.z + (c.z - p.z) * k, 0
            end
            i = i + 1
        end
    end

    -- A step of his own: away from an enemy he cannot shoot now, or out of your way. Returns true while he is on it.
    function W.own_step(dt, now)
        local p, T, FT, A = W.p, B.trail, CFG.friend.fight, CFG.friend.ai
        local you = W.you()
        if A.reviving or A.using or W.left > W.BACK_FAR + 2 then W.go = nil return false end
        if not W.go and now >= (W.think_at or 0) then
            W.think_at = now + 0.2
            local foe = FT.near_foe
            if foe and (foe.coming or FT.reloading or FT.healing or not FT.weapon) and flat(foe, p) < W.BACK_M then
                local d = math.max(0.05, flat(foe, p))
                local q = W.way(p, (p.x - foe.x) / d, (p.z - foe.z) / d, W.BACK_LEN, { 0, 40, -40, 80, -80, 110, -110 }, function(s) return flat(s, you) <= W.BACK_FAR end)
                if q then W.go, W.n.backs = { q = q, v = foe.swings and W.DODGE_V or W.BACK_V, back = true, stop = now + 1.5 }, W.n.backs + 1
                else W.n.cornered, W.think_at = W.n.cornered + 1, now + 0.6 end
            elseif flat(p, you) < W.ASIDE_M and math.abs(p.y - you.y) < 1 and now - (you.t or -10) < 0.5 and T[#T - 1] then
                local o = T[#T - 1]
                local mx, mz = you.x - o.x, you.z - o.z
                local ml = math.sqrt(mx * mx + mz * mz)
                if ml > 0.05 then
                    mx, mz = mx / ml, mz / ml
                    local side = (mx * (p.z - you.z) - mz * (p.x - you.x)) >= 0 and 1 or -1 -- the side of your way he is on already
                    local q = W.way(p, mx, mz, W.ASIDE_LEN, { 90 * side, 60 * side, -90 * side, -60 * side }, function(s) return flat(s, you) > W.ASIDE_M end)
                    if q then W.go, W.n.asides = { q = q, v = W.ASIDE_V, stop = now + 1.2 }, W.n.asides + 1 end
                end
            end
        end
        local g = W.go
        if not g then return false end
        local d = flat(p, g.q)
        local s = speed_to(g.v, 12, dt) * dt
        if s >= d or now > g.stop then W.go, s = nil, math.min(s, d) end
        if d > 0.001 then p.x, p.z = p.x + (g.q.x - p.x) / d * s, p.z + (g.q.z - p.z) / d * s end
        W.state = g.back and "backing off" or "stepping aside"
        return true
    end

    -- His place for this pose from the exe: written into target. Returns false when there is no trail yet (then the exe's place stands).
    function W.step(target, now)
        local T = B.trail
        if #T == 0 then return false end
        local gap = now - W.at
        local ex = W.exe
        W.exe, W.at = { x = target.x, z = target.z }, now
        if not W.p or gap > 10 then W.snap("he has just come")
        elseif W.resets ~= B.resets then W.snap("you are somewhere else")
        elseif ex and flat(ex, W.exe) > 3 + 6 * math.max(0, math.min(gap, 2)) then W.snap("the launcher moved him")
        end
        W.resets = B.resets
        target.x, target.z = W.p.x, W.p.z
        return true
    end

    -- Every frame, from update_remote in re7mp.lua before the body is smoothed: pos is the place the body, the distances and the revives read. Returns true when it is his own walk (then nothing is guessed ahead).
    function W.frame(pos, now, dt)
        if not W.on or not W.p or not B.own_on() or #B.trail == 0 then return false end
        dt = math.max(0.0001, math.min(0.1, dt))
        local p, r, lp = W.p, pstat.remote, state.local_pos
        local k = 1 - math.exp(-8 * dt)
        if lp then -- your speed (your place is noted about 25 times a second)
            local l = W.you_last
            if not l then W.you_last = { x = lp.x, z = lp.z, t = now }
            elseif now - l.t >= 0.1 then
                W.you_v = W.you_v + (math.min(6, flat(lp, l) / (now - l.t)) - W.you_v) * 0.5
                W.you_last = { x = lp.x, z = lp.z, t = now }
            end
        end
        local ox, oz = p.x, p.z
        if r and r.downed and now - r.at < 10 then W.go, W.state, W.v = nil, "down", 0
        elseif CFG.friend.mode.stay then W.go, W.state, W.v = nil, "stays put", 0
        elseif not W.own_step(dt, now) then W.follow(dt, now) end
        p = W.p
        if not p then return false end
        if W.jumped then -- put somewhere: the body does not glide there
            W.jumped, state.render_pos, W.vx, W.vz = false, nil, 0, 0
        else
            W.vx, W.vz = W.vx + ((p.x - ox) / dt - W.vx) * k, W.vz + ((p.z - oz) / dt - W.vz) * k
        end
        pos.x, pos.y, pos.z = p.x, p.y + CFG.EYE_HEIGHT, p.z
        local sp = math.sqrt(W.vx * W.vx + W.vz * W.vz)
        state.speed, state.vel = sp, { x = W.vx, z = W.vz }
        if sp > 0.3 then B.heading = { W.vx / sp, W.vz / sp } end
        return true
    end

    function W.report()
        local p = W.p
        return { on = W.on, state = W.state, at = p and { x = math.floor(p.x * 100) / 100, y = math.floor(p.y * 100) / 100, z = math.floor(p.z * 100) / 100 } or nil,
            speed = math.floor(W.v * 100) / 100, way_left_m = math.floor(W.left * 10) / 10, counts = W.n, last_put_beside_you = W.last_snap, last_error = W.last_error }
    end
end

----------------------------------------------------------------------------------------------
-- (10.8) THE FIGHTING FRIEND. While it acts for itself (CFG.friend.body) it shoots at the enemies that are NEAR YOU, with its own weapons and its own
-- ammo (what you gave it, see CFG.friend.catch and CFG.friend.guns), takes ammo out of its own inventory shot by shot and tells you when it runs out.
--   * TARGET: a live enemy he can see (FT.sees, 13.121) within NEAR_YOU m of YOU, within SELF_M m of him, or one that has just hit him; an attacking one first, else the nearest.
--   * WEAPON: the carried gun with ammo that does the most damage per second; it keeps it until its ammo is gone. The ammo is the gun's own kind
--     (HandgunBullet for a handgun, ShotgunBullet for a shotgun, ...).
--   * DAMAGE: the gun's table damage (CFG.wpn.DAMAGE) x the same scale the other player's shots use (HIT.gun_scale), handed to the game's own damage call
--     (HIT.apply) with the same correction for what the game really takes off. One shot every gap seconds, a reload after every magazine.
--   * SELF-HEAL: below heal_below % of its own health it uses a healing item from its own inventory on itself (2.4 s), unless it is busy with you.
--   * DAMAGE TAKEN (13.70): one hit per real swing of an enemy that is in reach of it and turned to it (FT.strikes, below); standing near it costs nothing. A hit takes the attack's own damage
--     (K.power_of, 13.121; hurt_pct % when it cannot be read; less while it blocks); the hit goes to the exe as the same "ff" event a friendly-fire hit uses, and at 1 health it goes down
--     and you get it up the usual way (F8 within 3 m, or a heal). The health lives in the exe; "hp:<n>" (exe 10.8) sets it for a heal.
-- None of it runs unless the friend is here and acts for itself.
----------------------------------------------------------------------------------------------
CFG.friend.fight = {
    on = true, heal_self = true, heal_below = 40, hurt_pct = 8,
    see_walls = true, SELF_M = 3.5, STRUCK_M = 8.0, STRUCK_S = 4.0, SWING_S = 1.5, struck = setmetatable({}, { __mode = "k" }), near_foe = nil, walled = 0, seen_at = setmetatable({}, { __mode = "k" }), ARM_M = 1.4, -- (13.121)
    NEAR_YOU = 5.0, NEAR_MIN = 2.0, NEAR_MAX = 25.0, REACH = 25.0,
    SCAN_EVERY = 0.25, HURT_REACH = 2.2, HURT_BLOCKED = 0.4,
    -- (10.10) "ethans friend should shoot slower, 300ms delay minimum": the shortest time between two of its shots, whatever the gun (a slider, 100-2000 ms)
    MIN_GAP = 0.3, MIN_GAP_LO = 0.1, MIN_GAP_HI = 2.0,
    USE_SECS = 2.4, HEAL_COOLDOWN = 4.0, LOW_AMMO = 5, OUT_TELL_EVERY = 25, NO_GUN_TELL_EVERY = 60, NO_HEAL_TELL_EVERY = 60,
    SAVE_EVERY = 2.0, SHOT_POSE_SECS = 0.4, DRAWN_SECS = 3.0, VERIFY_SECS = 2.0, WPN_EVERY = 10,
    -- per kind of gun: seconds between shots, rounds in a magazine, seconds to reload, the damage when the gun is not in CFG.wpn.DAMAGE
    FAMILY = {
        handgun = { gap = 0.55, mag = 15, reload = 1.7, dmg = 100 },
        shotgun = { gap = 1.1, mag = 6, reload = 2.4, dmg = 90 },
        machinegun = { gap = 0.14, mag = 30, reload = 2.0, dmg = 50 },
        magnum = { gap = 1.3, mag = 6, reload = 2.6, dmg = 1200 },
        grenadelauncher = { gap = 1.6, mag = 1, reload = 2.5, dmg = 300 }, -- (13.70)
        burner = { gap = 0.3, mag = 100, reload = 2.5, dmg = 20 },
        other = { gap = 0.8, mag = 10, reload = 2.0, dmg = 100 },
    },
    target = nil, targets_near = 0, hurters = {}, scan_at = -10, scans = 0,
    weapon = nil, mag_left = 0, next_shot_at = 0, reload_until = 0, reloading = false,
    aiming = false, drawn = false, can_shoot = false, draw_until = 0, shot_until = 0,
    healing = nil, last_heal_at = -100, verify = nil, exe_old = false,
    dead = setmetatable({}, { __mode = "k" }), DEAD_SKIP = 8, was_down = false,
    out_told_at = -100, no_gun_told_at = -100, no_heal_told_at = -100, low_told = nil,
    dirty = false, saved_at = -10, wpn_told = nil, wpn_told_at = -100,
    state = "not here", last = "nothing yet", last_tell = nil,
    stats = { shots = 0, hits = 0, failed = 0, damage_dealt = 0, kills = 0, ammo_used = 0, reloads = 0, out_of_ammo = 0, no_gun = 0, low_ammo = 0,
        heals = 0, heals_stopped = 0, no_heal_item = 0, hurts = 0, damage_taken = 0, times_down = 0, exe_old_hits = 0 },
}

do
    local FT = CFG.friend.fight
    local B = CFG.friend.body
    local function clampn(v, lo, hi) return math.max(lo, math.min(hi, v)) end

    function FT.note(text)
        FT.last = text
        H.note("Ethan's friend: " .. text)
    end

    -- Something it says to you: the chat's top-left lines and the journal.
    function FT.tell(text)
        FT.last_tell = text
        chat_add(CFG.friend.NAME, text)
        say("friend: " .. text)
    end

    function FT.key(id) return (tostring(id):lower():gsub("[^%w]", "")) end

    local FAMILIES = { "shotgun", "machinegun", "magnum", "handgun", "grenadelauncher", "burner" } -- (13.70: the launcher and the burner)

    function FT.weapon_family(id)
        local k = FT.key(id)
        for _, f in ipairs(FAMILIES) do
            if k:find(f, 1, true) then return f end
        end
        return "other"
    end

    -- The kind of gun this ammunition fits ("handgun", ...), or nil when the item is not ammunition. The game's own category (2 = ammo) wins when it is known.
    function FT.ammo_family(id)
        if type(id) ~= "string" then return nil end
        local k, cat = FT.key(id), items.cat_cache[id]
        if cat ~= nil and cat ~= 2 then return nil end
        if cat == nil and not (k:find("bullet", 1, true) or k:find("ammo", 1, true) or k:find("shell", 1, true) or k:find("cartridge", 1, true)) then return nil end
        for _, f in ipairs(FAMILIES) do
            if k:find(f, 1, true) then return f end
        end
        if k:find("shell", 1, true) then return "shotgun" end
        if k:find("^flame") or k:find("^acid") then return "grenadelauncher" end -- (13.70) FlameBulletS is the launcher's: as "other" it fitted every gun
        return "other"
    end

    function FT.is_gun(id)
        if FT.ammo_family(id) then return false end
        local key = FT.key(id)
        if key:find("parts", 1, true) or key:find("broken", 1, true) or key:find("repair", 1, true) then return false end -- (13.70) BurnerPartsA and a broken gun are not guns
        if FT.weapon_family(id) ~= "other" then return true end
        local kind = CFG.wpn.kind_of(id)
        if kind == "gun" then return true end
        return kind == nil and items.cat_cache[id] == 1 and not FT.key(id):find("knife", 1, true)
    end

    -- What it carries that matters here: guns { id, family }, and the ammo per kind { total, ids = { id, ... } }.
    function FT.arsenal()
        local F = CFG.friend
        F.load()
        local guns, ammo = {}, {}
        local ids = {}
        for id, n in pairs(F.inv) do
            if n >= 1 then ids[#ids + 1] = id end
        end
        table.sort(ids)
        for _, id in ipairs(ids) do
            local n = F.inv[id]
            local af = FT.ammo_family(id)
            if af then
                local a = ammo[af] or { total = 0, ids = {} }
                ammo[af] = a
                a.total = a.total + n
                a.ids[#a.ids + 1] = id
            elseif FT.is_gun(id) then
                guns[#guns + 1] = { id = id, family = FT.weapon_family(id) }
            end
        end
        return guns, ammo
    end

    function FT.damage_of(gun)
        local d = CFG.wpn.damage_of(gun.id)
        return d or FT.FAMILY[gun.family].dmg
    end

    -- The gun it shoots with: the one it already has while it still has ammo, else the best it can load (most damage per second).
    function FT.pick_weapon()
        local guns, ammo = FT.arsenal()
        local W = FT.weapon
        if W then
            for _, g in ipairs(guns) do
                if g.id == W.id and ((ammo[g.family] and ammo[g.family].total >= 1) or (ammo.other and ammo.other.total >= 1)) then
                    return W, #guns, ammo
                end
            end
        end
        local best, best_dps
        for _, g in ipairs(guns) do
            local af = (ammo[g.family] and ammo[g.family].total >= 1) and g.family or ((ammo.other and ammo.other.total >= 1) and "other" or nil) -- (ammo whose kind the name does not tell fits any gun)
            if af then
                local fam = FT.FAMILY[g.family]
                local dmg = FT.damage_of(g)
                local dps = dmg / fam.gap
                if not best or dps > best_dps then best, best_dps = { id = g.id, family = g.family, ammo_family = af, damage = dmg }, dps end
            end
        end
        if best and (not W or W.id ~= best.id) then
            FT.mag_left, FT.reloading, FT.reload_until = math.min(FT.FAMILY[best.family].mag, ammo[best.ammo_family].total), false, 0
            say(string.format("friend: it takes up its %s (%s, %d damage a shot, %d rounds)", best.id, best.family, best.damage, ammo[best.ammo_family].total))
        end
        return best, #guns, ammo
    end

    function FT.ammo_left(family)
        local _, ammo = FT.arsenal()
        return ammo[family] and ammo[family].total or 0
    end

    -- One round out of its inventory (the first ammunition item of the gun's kind). Returns the id or nil.
    function FT.use_round(family)
        local F = CFG.friend
        local _, ammo = FT.arsenal()
        local a = ammo[family]
        if not a then return nil end
        local id = a.ids[1]
        F.inv[id] = (F.inv[id] or 0) - 1
        if F.inv[id] <= 0 then F.inv[id] = nil end
        FT.dirty = true
        FT.stats.ammo_used = FT.stats.ammo_used + 1
        return id
    end

    function FT.flush(now)
        if FT.dirty and now - FT.saved_at >= FT.SAVE_EVERY then
            FT.dirty, FT.saved_at = false, now
            CFG.friend.save()
        end
    end

    -- The friend's own health as the exe reports it: hp, max, down. nil when nothing was heard lately.
    function FT.health(now)
        local r = pstat.remote
        if not (r and r.hp and r.at and now - r.at < 15) then return nil end
        return r.hp, (r.max and r.max > 0) and r.max or 1000, r.downed == true
    end

    -- (13.121) Can he see it? Its head, chest or a low part (a crawling one); the same check an enemy looks for a player with. Line of sight was ignored until now ("the ray casts are not reliable"): that
    -- was the old occlusion check, this one has worked for Marguerite since 13.9992. true too when it cannot be told, so he is never disarmed by a check that fails.
    function FT.sees(from, e, p)
        if not FT.see_walls then return true end
        local W = CFG.friend.walk
        local a = { x = from.x, y = from.y - 0.1, z = from.z }
        local okh, h = pcall(function() local j = e.xf:call("getJointByName", "Head") return j and j:call("get_Position") end)
        local pts = { { x = p.x, y = p.y + 1.2, z = p.z }, { x = p.x, y = p.y + 0.4, z = p.z } }
        if okh and h ~= nil and finite(h.x) and finite(h.y) and finite(h.z) then table.insert(pts, 1, h) end
        for _, q in ipairs(pts) do
            if W.blocked(a, q) ~= true then return true end
        end
        return false
    end

    -- Look at the enemies: the one to shoot at (nearest to YOU within NEAR_YOU, and within REACH of the friend) and the ones that reach the friend.
    function FT.scan(now)
        FT.scan_at, FT.scans = now, FT.scans + 1
        local lp, r = state.local_pos, state.remote
        local was = FT.target and FT.target.e
        FT.target, FT.targets_near, FT.hurters, FT.near_foe, FT.walled = nil, 0, {}, nil, 0
        if not (lp and r and r.pos) then return end
        local gy = lp.y - CFG.EYE_HEIGHT
        local bd
        for _, e in ipairs(B.enemy_list(now)) do
            local okp, p = pcall(function() return e.xf:call("get_Position") end)
            if okp and p ~= nil and finite(p.x) and finite(p.y) and finite(p.z) and math.abs(p.y - gy) < 4 then
                local dp = math.sqrt((p.x - lp.x) ^ 2 + (p.z - lp.z) ^ 2)
                local df = math.sqrt((p.x - r.pos.x) ^ 2 + (p.z - r.pos.z) ^ 2)
                -- (13.121) he looks after himself too: one close to him, or one that has hit him, wherever you are
                local hit_him = FT.struck[e] and now - FT.struck[e] < FT.STRUCK_S
                local wanted = (dp <= FT.NEAR_YOU and df <= FT.REACH) or df <= FT.SELF_M or (hit_him and df <= FT.STRUCK_M)
                if (wanted or df <= FT.HURT_REACH) and not (FT.dead[e] and now - FT.dead[e] < FT.DEAD_SKIP) then
                    if B.is_live(e, p) then
                        local seen = wanted and FT.sees(r.pos, e, p)
                        if wanted and not seen then FT.walled = FT.walled + 1 end
                        if seen then
                            FT.targets_near = FT.targets_near + 1
                                                        -- the nearest to either of you; one that is attacking (a swing just now, or it has hit him) comes first; the one he is on already keeps a small lead
                            local okw, sw = pcall(function() return FT.strikes.at[e.go:get_address()] end)
                            local swings = okw and sw ~= nil and now - sw < 0.6
                            -- (the owner, 29 Dec: "we need him to avoid enemies going for him") is it coming at him? Its distance falls by 0.3 m/s or more, or it swings, or it is at arm's length
                            local was_at = FT.seen_at[e]
                            local coming = was_at and now > was_at.t and now - was_at.t < 1 and (was_at.d - df) / (now - was_at.t) > 0.3
                            FT.seen_at[e] = { d = df, t = now }
                            if df <= CFG.friend.walk.BACK_M and (not FT.near_foe or df < FT.near_foe.dist) then
                                FT.near_foe = { x = p.x, y = p.y, z = p.z, dist = df, coming = coming or swings or hit_him or df < FT.ARM_M, swings = swings }
                            end
                            local score = math.min(dp, df + 0.5) - ((hit_him or (okw and sw and now - sw < FT.SWING_S)) and 3 or 0) - (e == was and 0.4 or 0)
                            if not bd or score < bd then
                                bd = score
                                FT.target = { e = e, name = e.name, x = p.x, y = p.y, z = p.z, dist_you = dp, dist_it = df }
                            end
                        end
                        if df <= FT.HURT_REACH then FT.hurters[#FT.hurters + 1] = e end
                    end
                end
            end
        end
    end

    -- (10.10) the seconds between two shots of a kind of gun: the gun's own gap, never shorter than the minimum (300 ms unless the slider says otherwise)
    function FT.gap_of(family)
        local fam = FT.FAMILY[family] or FT.FAMILY.other
        return math.max(fam.gap, FT.MIN_GAP)
    end

    -- One shot at the target. Returns true when a round was fired.
    function FT.shoot(now, t, W)
        local st = FT.stats
        local HIT = enemy.hit -- (the enemy hit code's table)
        if not HIT then return false end
        local hp0 = read_health(t.e)
        if type(hp0) == "number" and hp0 == 0 then -- already at 0: no round is wasted (the game may take a while to say the enemy is dead)
            FT.dead[t.e], FT.target = now, nil
            return false
        end
        local id = FT.use_round(W.ammo_family or W.family)
        if not id then return false end
        FT.mag_left = FT.mag_left - 1
        FT.next_shot_at = now + FT.gap_of(W.family)
        FT.shot_until = now + FT.SHOT_POSE_SECS
        st.shots = st.shots + 1
        local scale = HIT.gun_scale or 2.1
        local meant = clampn(math.floor(W.damage * scale + 0.5), 1, HIT.MAX)
        local handed = meant
        local rr = HIT.ratios[t.name] or HIT.ratio -- the game's own multiplier for this enemy, when earlier hits measured it
        if rr and rr > 0 then handed = clampn(math.floor(meant / rr + 0.5), 1, 3 * HIT.MAX) end
        local ok, okc, how, before, after = pcall(HIT.apply, t.e, handed)
        if not ok then okc, how, before, after = false, tostring(okc), -1, -1 end
        if okc then
            st.hits = st.hits + 1
            if type(before) == "number" and type(after) == "number" and before >= 0 and after >= 0 and before > after then st.damage_dealt = st.damage_dealt + (before - after) end
            if (how == "addManualDamage" or how == "addHitDamage") and type(before) == "number" and before > 0 then
                HIT.pending[#HIT.pending + 1] = { e = t.e, name = t.name, before = before, handed = handed, at = now }
                while #HIT.pending > 4 do table.remove(HIT.pending, 1) end
            end
            local dead = false
            if type(after) == "number" and after <= 0 then dead = true else
                local okd, d = pcall(enemy_is_dead, t.e)
                dead = okd and d == true
            end
            if dead then
                st.kills = st.kills + 1
                FT.dead[t.e], FT.target = now, nil
            end
            FT.last = string.format("shot %s at %s (%.1f m from you): %d meant, %d handed, by %s, health %s -> %s%s", W.id, tostring(t.name), t.dist_you,
                meant, handed, tostring(how), tostring(before), tostring(after), dead and " (dead)" or "")
        elseif tostring(how):find("^it is in a grab") or tostring(how):find("^not now") or tostring(how):find("^paused for") then
            -- (13.69) the game takes no hit at this moment (a grab, a cutscene, a load): the round goes back and he looks again in a second. It was spent for nothing before.
            local F = CFG.friend
            F.inv[id] = (F.inv[id] or 0) + 1
            FT.mag_left, FT.next_shot_at, FT.shot_until = FT.mag_left + 1, now + 1.0, now
            st.shots, st.ammo_used, st.held = st.shots - 1, st.ammo_used - 1, (st.held or 0) + 1
            FT.last = "held its fire: " .. tostring(how)
            return false
        else
            st.failed = st.failed + 1
            FT.last = string.format("shot %s at %s: the game would not take the damage (%s)", W.id, tostring(t.name), tostring(how))
        end
        say("friend: " .. FT.last)
        local af = W.ammo_family or W.family
        local left = FT.ammo_left(af)
        if left > 0 and left <= FT.LOW_AMMO and FT.low_told ~= af then
            FT.low_told = af
            st.low_ammo = st.low_ammo + 1
            FT.tell(string.format("Running low on %s ammo: %d left.", af == "other" and "its" or af, left))
        elseif left > FT.LOW_AMMO then
            if FT.low_told == af then FT.low_told = nil end
        end
        if left <= 0 then
            FT.mag_left = 0
        elseif FT.mag_left <= 0 then
            FT.reloading, FT.reload_until = true, now + FT.FAMILY[W.family].reload
            st.reloads = st.reloads + 1
        end
        return true
    end

    -- Tells the other side's script which gun it holds, so the body can show it (the same event a real player sends). Only when it changes (and every WPN_EVERY s).
    function FT.show_weapon(now)
        local arg = (FT.drawn and FT.weapon) and CFG.wpn.arg_of(FT.weapon.id) or "none"
        if arg ~= FT.wpn_told or now - FT.wpn_told_at >= FT.WPN_EVERY then
            FT.wpn_told, FT.wpn_told_at = arg, now
            pcall(CFG.wpn.on_remote, arg, now)
        end
    end

    function FT.set_hp(n)
        n = math.max(2, math.min(1000, math.floor(n + 0.5)))
        pcall(net_send, CFG.who.BOT_MSG, "hp:" .. n)
        return n
    end

    function FT.stop_heal(why)
        local u = FT.healing
        FT.healing = nil
        if u then
            FT.stats.heals_stopped = FT.stats.heals_stopped + 1
            FT.note(string.format("stopped using the %s on itself: %s (nothing spent)", u.id, why))
        end
    end

    function FT.finish_heal(u, now, hp, mx)
        local F, A = CFG.friend, CFG.friend.ai
        FT.healing = nil
        if (F.inv[u.id] or 0) < 1 then
            FT.stats.heals_stopped = FT.stats.heals_stopped + 1
            FT.note("it no longer carries a " .. u.id .. ": nothing used")
            return
        end
        local target = FT.set_hp(math.min(mx, hp + mx * u.pct / 100))
        F.inv[u.id] = F.inv[u.id] - 1
        if F.inv[u.id] <= 0 then F.inv[u.id] = nil end
        F.save()
        FT.last_heal_at = now
        FT.stats.heals = FT.stats.heals + 1
        FT.verify = { want = target, at = now, max = mx }
        FT.note(string.format("used a %s on itself: health %.0f -> %d of %.0f (%d left)", u.id, hp, target, mx, F.inv[u.id] or 0))
        chat_add(F.NAME, string.format("Used a %s on myself.", u.id))
    end

    -- Did the exe take the new health? An exe from before 10.8 does not know "hp:<n>": then only "up" works, and it gives back all of it.
    function FT.check_verify(now, hp, mx)
        local v = FT.verify
        if not v or now - v.at < FT.VERIFY_SECS then return end
        FT.verify = nil
        if hp and hp >= v.want - 5 then return end
        FT.stats.exe_old_hits = FT.stats.exe_old_hits + 1
        FT.exe_old = true
        if v.want >= 0.9 * v.max then
            pcall(net_send, CFG.who.BOT_MSG, "up")
            FT.note("the exe did not take the exact health (it is older than 10.8: rebuild re7mp.exe): used \"up\" instead, which gives back all of it")
        else
            FT.note("the exe did not take the exact health (it is older than 10.8: rebuild re7mp.exe), so its health stays where it was")
        end
    end

    function FT.heal_tick(now, hp, mx, down)
        local A = CFG.friend.ai
        if FT.healing then
            local u = FT.healing
            if down then FT.stop_heal("it went down") return end
            if not FT.heal_self then FT.stop_heal("self-heal was switched off") return end
            if hp and mx and hp / mx * 100 > 99 then FT.stop_heal("its health is full already") return end
            state.remote_heal_until = now + 0.3
            if now - u.since >= FT.USE_SECS then FT.finish_heal(u, now, hp or 0, mx or 1000) end
            return
        end
        if not FT.heal_self or down or not hp or not mx or mx <= 0 then return end
        if (A and (A.using or A.reviving)) or pstat.downed then return end -- you come first
        local pct = hp / mx * 100
        if pct > FT.heal_below then FT.no_heal_told_at = -100 return end
        if now - FT.last_heal_at < FT.HEAL_COOLDOWN then return end
        local list = A.carried_heals()
        if #list == 0 then
            if now - FT.no_heal_told_at >= FT.NO_HEAL_TELL_EVERY then
                FT.no_heal_told_at = now
                FT.stats.no_heal_item = FT.stats.no_heal_item + 1
                FT.tell(string.format("I'm hurt (%.0f%%) and I have nothing to heal with. Discard a Herb next to me.", pct))
            end
            return
        end
        local pick = list[#list]
        for _, e in ipairs(list) do -- the weakest that lifts it back over the threshold, else the strongest
            if pct + e.pct > FT.heal_below then pick = e break end
        end
        FT.healing = { id = pick.id, pct = pick.pct, since = now }
        FT.note(string.format("is using a %s on itself (its health %.0f%%, it gives %d%%, %.1f s)", pick.id, pct, pick.pct, FT.USE_SECS))
    end

    -- (13.70, the owner: "it should only get hurt when an enemy hits it rather than draining health") WHEN AN ENEMY REALLY SWINGS. Before, every enemy within 1.6 m took health off every 1.2 s.
    -- Read in re7.exe: app.Collision.HitController.update calls requestCollider(id) while an attack's sequence puts out the shape that hurts, and at no other time a blow can land; the controller
    -- sits on the enemy or on what it holds (Jack's shovel), so the owner and everything above the object are noted. EnemyActionController.isNowAttacking is true only when the action that runs
    -- is of an attack kind. Both must be true. The game cannot hit his body itself (it has no damage controller), so reach and direction are judged here.
    FT.strikes = { at = {}, power = {}, real = 0, guessed = 0, REAL_MIN = 5, swings = setmetatable({}, { __mode = "k" }), hooked = nil, watching = false, seen = 0, REACH = 2.0, FRONT = 0.35, FRESH = 0.15, NEXT_S = 0.5 }
    local K = FT.strikes
    -- (13.121, the owner: "make actual damage rather than making him drain health") HOW HARD this attack hits: app.Collision.AttackUserData.Damage of the shape's id, x the controller's AttackValueGain,
    -- x DamageRate of the difficulty (what app.PlayerDamageController.calcDamage does for you; our balancing scales the same number). nil = not readable: then hurt_pct % as before.
    function K.power_of(hc, id)
        local rsc = hc:get_field("RequestSetCollider")
        local u = rsc and id and rsc:call("getRequestSetUserData(System.UInt32)", id)
        if not u then return nil end
        if not u:get_type_definition():is_a("app.Collision.AttackUserData") then return "no attack" end -- (a shape that is HIT, not one that hits: two football dolls in the garage put out all 550)
        local d, gain, rate = tonumber(u:get_field("Damage")), tonumber(hc:get_field("AttackValueGain")) or 1, 1
        if not d or d <= 0 then return nil end
        local mgr = sdk.get_managed_singleton("app.BattleRankManager")
        local rp = mgr and mgr:call("get_rankParameter")
        if rp then rate = tonumber(rp:get_field("DamageRate")) or 1 end
        K.last_power = { damage = d, gain = gain, rate = rate }
        return d * gain * rate
    end
    -- (about 550 of these a second in the garage, 29 Dec: who it belongs to and how hard it hits are kept for a second for each controller)
    K.known, K.known_at = {}, 0
    function K.saw(hc, now, id)
        if now - K.known_at > 1 then K.known, K.known_at = {}, now end
        local a = hc:get_address()
        local c = K.known[a]
        if not c then
            c = { who = {}, power = {} }
            local owner = hc:get_field("AttackOwner")
            if owner then c.who[#c.who + 1] = owner:get_address() end
            local xf = hc:call("get_GameObject"):call("get_Transform")
            for _ = 1, 12 do
                if xf == nil then break end
                c.who[#c.who + 1] = xf:call("get_GameObject"):get_address()
                xf = xf:call("get_Parent")
            end
            K.known[a] = c
        end
        local pw = c.power[id or 0]
        if pw == nil then
            local ok, v = pcall(K.power_of, hc, id)
            if not ok then K.power_error, v = tostring(v):sub(1, 120), nil end
            pw = v or false
            c.power[id or 0] = pw
        end
        if pw == "no attack" then return end
        for _, w in ipairs(c.who) do
            local p0 = now - (K.at[w] or -1) <= K.FRESH and K.power[w] or nil -- (several shapes at once: the hardest counts)
            K.at[w], K.power[w] = now, (p0 and (not pw or p0 > pw)) and p0 or pw or nil
        end
        K.seen = K.seen + 1
    end
    function K.hook()
        if K.hooked ~= nil then return end
        local td = sdk.find_type_definition("app.Collision.HitController")
        local m = td and td:get_method("requestCollider(System.UInt32)")
        K.hooked = m ~= nil and pcall(sdk.hook, m, function(args)
            if K.watching then
                local ok, err = pcall(function() K.saw(sdk.to_managed_object(args[2]), os.clock(), sdk.to_int64(args[3]) % 4294967296) end)
                if not ok then K.last_error = tostring(err):sub(1, 120) end
            end
        end, function(ret) return ret end) == true
        say("friend: enemy swings are " .. (K.hooked and "watched" or "NOT readable in this game: nothing hurts him"))
    end
    -- Does this enemy land a blow on him now? One answer "yes" per swing (a pause of NEXT_S between two shapes is the next swing).
    function K.lands(e, now)
        local at = K.at[e.go:get_address()]
        if not at or now - at > K.FRESH then return false end
        local w = K.swings[e]
        if not w or at - w.last > K.NEXT_S then w = { hit = false } K.swings[e] = w end
        w.last = at
        if w.hit then return false end
        local ac = e.friend_ac
        if ac == nil then
            for _, c in ipairs(CFG.mold.items(e.go:call("get_Components"))) do
                if c:get_type_definition():is_a("app.EnemyActionController") then ac = c break end
            end
            e.friend_ac = ac or false
        end
        -- (13.121) SEEN: isNowAttacking is false through every one of garage Jack's swings, so he could never hurt him. An attack with real damage (a push has 1) speaks for itself; it is asked only without one.
        local real = K.power[e.go:get_address()]
        if not (real and real >= K.REAL_MIN) and ac and ac:call("isNowAttacking") ~= true then FT.stats.not_an_attack = (FT.stats.not_an_attack or 0) + 1 return false end
        local p, z, r = e.xf:call("get_Position"), e.xf:call("get_AxisZ"), state.remote.pos
        local dx, dz = r.x - p.x, r.z - p.z
        local d = math.sqrt(dx * dx + dz * dz)
        if d > K.REACH then return false end
        local zl = math.sqrt(z.x * z.x + z.z * z.z)
        if d > 0.5 and zl > 0.1 and (dx * z.x + dz * z.z) / (d * zl) < K.FRONT then return false end -- (turned away from him)
        w.hit = true
        return true
    end

    function FT.hurt_tick(now, hp, mx, down)
        K.watching = not down and FT.hurt_pct > 0
        if not K.watching then return end
        K.hook()
        mx = mx or 1000 -- (the exe has not reported its health yet: its health is 1000 at the start)
        for _, e in ipairs(FT.hurters) do
            local ok, lands = pcall(K.lands, e, now)
            if not ok then K.last_error = tostring(lands):sub(1, 120)
            elseif lands then
                local real = K.power[e.go:get_address()]
                if real then K.real = K.real + 1 else K.guessed = K.guessed + 1 end
                local dmg = (real or mx * FT.hurt_pct / 100) * (B.blocking and FT.HURT_BLOCKED or 1)
                dmg = math.max(1, math.min(600, math.floor(dmg + 0.5)))
                FT.struck[e] = now -- (13.121)
                if pstat.send_event then pcall(pstat.send_event, "ff", tostring(dmg)) end
                FT.stats.hurts, FT.stats.damage_taken = FT.stats.hurts + 1, FT.stats.damage_taken + dmg
                FT.note(string.format("%s hit it: it takes %d damage%s", tostring(e.name), dmg, B.blocking and " (blocking)" or ""))
            end
        end
        if now - (K.swept or 0) > 5 then -- (old notes go)
            K.swept = now
            for k, t in pairs(K.at) do if now - t > 2 then K.at[k], K.power[k] = nil, nil end end
        end
    end

    function FT.update(now)
        FT.flush(now)
        local okg, errg = pcall(CFG.friend.guns.update, now) -- (13.69)
        if not okg then CFG.friend.guns.last_error = tostring(errg):sub(1, 120) end
        local active = B.own_on() and peer_present(now)
        if not active then
            FT.target, FT.aiming, FT.drawn, FT.can_shoot, FT.hurters, FT.near_foe = nil, false, false, false, {}, nil
            if FT.healing then FT.healing = nil end
            FT.strikes.watching = false
            FT.state = CFG.friend.present() and "it is not acting for itself" or "not here"
            return
        end
        local hp, mx, down = FT.health(now)
        if down and not FT.was_down then
            FT.stats.times_down = FT.stats.times_down + 1
            FT.note("it is down")
        end
        FT.was_down = down == true
        FT.check_verify(now, hp, mx)
        if now - FT.scan_at >= FT.SCAN_EVERY then
            local ok, err = pcall(FT.scan, now)
            if not ok then FT.target, FT.hurters, FT.near_foe, FT.state = nil, {}, nil, "enemy read failed: " .. tostring(err):sub(1, 80) end
        end
        FT.heal_tick(now, hp, mx, down)
        FT.hurt_tick(now, hp, mx, down)
        local A = CFG.friend.ai
        local busy = FT.healing ~= nil or (A and (A.using ~= nil or A.reviving ~= nil))
        FT.can_shoot, FT.aiming = false, false
        if down then
            FT.drawn, FT.state = false, "down"
        elseif not FT.on then
            FT.drawn, FT.state = false, "shooting is switched off"
        else
            local t = FT.target
            local W, ngun, ammo = FT.pick_weapon()
            FT.weapon = W
            if t then FT.draw_until = now + FT.DRAWN_SECS end
            if FT.reloading and now >= FT.reload_until then -- (13.121: was done only with a target; "reloading" now makes him back off, so it has to end by itself)
                FT.reloading = false
                if W then FT.mag_left = math.min(FT.FAMILY[W.family].mag, FT.ammo_left(W.ammo_family or W.family)) end
            end
            if busy then
                FT.state = "busy with a heal"
            elseif not t then
                FT.state = W and (FT.walled > 0 and "ready: an enemy is near, behind a wall" or "ready: nothing near you to shoot at") or (ngun > 0 and "no ammo" or "no gun")
            elseif not W then
                if ngun > 0 then
                    FT.state = "out of ammo"
                    if now - FT.out_told_at >= FT.OUT_TELL_EVERY then
                        FT.out_told_at = now
                        FT.stats.out_of_ammo = FT.stats.out_of_ammo + 1
                        FT.tell("I'm out of ammo! Discard some next to me.")
                    end
                else
                    FT.state = "no gun"
                    if now - FT.no_gun_told_at >= FT.NO_GUN_TELL_EVERY then
                        FT.no_gun_told_at = now
                        FT.stats.no_gun = FT.stats.no_gun + 1
                        FT.tell("I have nothing to shoot with. Pick up a gun and I can use one too.")
                    end
                end
            else
                FT.aiming = true
                if FT.reloading then
                    FT.state = string.format("reloading (%.1f s)", math.max(0, FT.reload_until - now))
                elseif now >= FT.next_shot_at then
                    FT.can_shoot = true
                    FT.state = "shooting"
                    FT.shoot(now, t, W)
                else
                    FT.can_shoot = true
                    FT.state = "aiming at " .. tostring(t.name)
                end
                if FT.reloading then FT.can_shoot = false end
            end
            FT.drawn = FT.weapon ~= nil and (FT.aiming or now < FT.draw_until)
        end
        FT.show_weapon(now)
    end

    function FT.report()
        local guns, ammo = FT.arsenal()
        local hp, mx, down = FT.health(os.clock())
        local ammo_out = {}
        for fam, a in pairs(ammo) do ammo_out[fam] = a.total end
        local gl = {}
        for _, g in ipairs(guns) do gl[#gl + 1] = { id = g.id, kind = g.family, damage = FT.damage_of(g) } end
        return { shoots = FT.on, state = FT.state, target = FT.target and { name = FT.target.name, metres_from_you = math.floor(FT.target.dist_you * 10) / 10,
                metres_from_it = math.floor(FT.target.dist_it * 10) / 10 } or nil,
            enemies_in_reach = FT.targets_near, line_of_sight = FT.see_walls and "needed" or "ignored", behind_a_wall = FT.walled, wall_checks = CFG.aim and CFG.aim.eye and CFG.aim.eye.n, near_you_m = FT.NEAR_YOU, reach_m = FT.REACH, shortest_gap_ms = math.floor(FT.MIN_GAP * 1000 + 0.5),
            weapon = FT.weapon and { id = FT.weapon.id, kind = FT.weapon.family, damage = FT.weapon.damage, rounds_in_magazine = FT.mag_left, reloading = FT.reloading, ms_between_shots = math.floor(FT.gap_of(FT.weapon.family) * 1000 + 0.5) } or nil,
            guns = gl, ammo = ammo_out, drawn = FT.drawn, aiming = FT.aiming,
            health = hp and { hp = hp, max = mx, percent = math.floor(hp / mx * 100), down = down } or nil,
            heals_itself = FT.heal_self, heals_below_percent = FT.heal_below, healing_now = FT.healing and FT.healing.id or nil, exe_older_than_10_8 = FT.exe_old,
            enemies_hurt_it_by_percent = FT.hurt_pct, strikes = { hooked = K.hooked, shapes_seen = K.seen, real_damage = K.real, flat_damage = K.guessed, last_attack = K.last_power, damage_error = K.power_error, last_error = K.last_error }, -- (13.70)
            stats = FT.stats, last = FT.last, last_said = FT.last_tell, scans = FT.scans }
    end
end

----------------------------------------------------------------------------------------------
-- (10.9) AFTER A GAME OVER Ethan's friend gets up at full health and is put next to you ("after a game over, ethans friend should revive and teleport to me").
-- The game over is the game's own signal (RE7.on_death_signal: the game mode changing to game over). The reload that follows puts you at the last
-- checkpoint, somewhere else: a friend that was down stays where it fell and one that is closer than 40 m would only walk after you. So when the reload has
-- FINISHED (the loading gate, CFG.busy, was shut and has been open for WAIT_AFTER_LOAD s; or GIVE_UP s after the game over when no load was seen) the script
-- sends the exe the command "revive" (kind 11; exe 10.9: up at full health, put next to you, "up" + a health report come back) and, for an exe from before
-- 10.9 that does not know it, "up" (it gets up where it is). Nothing happens unless the friend is here. A switch in the panel, and a button to try it.
----------------------------------------------------------------------------------------------
CFG.friend.over = {
    on = true, WAIT_AFTER_LOAD = 2.0, GIVE_UP = 45, GIVE_UP_ABSENT = 120,
    armed_at = nil, why = nil, saw_load = false, load_end = nil, armed_n = 0, sent_n = 0, last = "no game over yet", last_at = nil,
}
do
    local O = CFG.friend.over

    -- A game over was signalled (RE7.on_death_signal; it can be signalled more than once while the screen is up: only the first arms).
    function O.arm(why, now)
        now = now or os.clock()
        if O.armed_at then return end
        O.armed_n = O.armed_n + 1
        if not O.on then O.last = "game over (" .. tostring(why) .. "): the switch 'after a game over it gets up and comes to me' is off" return end
        if not CFG.friend.present() then O.last = "game over (" .. tostring(why) .. "): Ethan's friend is not here, nothing to do" return end
        O.armed_at, O.why, O.saw_load, O.load_end = now, tostring(why), false, nil
        O.last = "game over (" .. tostring(why) .. "): waiting for the reload to finish"
    end

    -- Revive it and bring it to you now (the end of the wait, and the panel's button).
    function O.fire(now, why)
        now = now or os.clock()
        O.armed_at = nil
        O.sent_n = O.sent_n + 1
        pcall(CFG.friend.walk.snap, "after the game over") -- (13.121)
        pcall(net_send, CFG.who.BOT_MSG, "revive")
        pcall(net_send, CFG.who.BOT_MSG, "up") -- (an exe from before 10.9 ignores "revive": it at least gets up, where it is)
        pcall(function()
            local FT = CFG.friend.fight
            if FT.healing and FT.stop_heal then FT.stop_heal("game over") end
            if FT.tell then FT.tell("I'm back. Coming to you.") end
        end)
        O.last, O.last_at = "told Ethan's friend to revive and come to you (" .. tostring(why) .. ")", now
        say("friend: " .. O.last)
    end

    function O.tick(now)
        if not O.armed_at then return end
        if not O.on then O.armed_at = nil O.last = "switched off while waiting" return end
        if not CFG.friend.present() then
            if now - O.armed_at > O.GIVE_UP_ABSENT then O.armed_at = nil O.last = "game over: Ethan's friend was not here for " .. O.GIVE_UP_ABSENT .. " s, dropped" end
            return
        end
        if CFG.busy and CFG.busy.busy then
            O.saw_load, O.load_end = true, nil
        elseif O.saw_load and not O.load_end then
            O.load_end = now
        end
        if O.saw_load and O.load_end and now - O.load_end >= O.WAIT_AFTER_LOAD then
            O.fire(now, "the reload after the game over has finished")
        elseif not O.saw_load and now - O.armed_at >= O.GIVE_UP then
            O.fire(now, "no reload seen " .. O.GIVE_UP .. " s after the game over")
        end
    end

    function O.report()
        return { on = O.on, waiting = O.armed_at ~= nil, waiting_s = O.armed_at and math.floor((os.clock() - O.armed_at) * 10) / 10 or nil, load_seen = O.saw_load,
            game_overs_seen = O.armed_n, revives_sent = O.sent_n, last = O.last, wait_after_load_s = O.WAIT_AFTER_LOAD, give_up_s = O.GIVE_UP }
    end
end


-- (10.26) FOLLOW OR STAY: one key in the game. Until 10.25 this was three radios in re7mp.exe (follows you / stays put / beside you); they are gone
-- from the exe, and "beside you" is gone altogether. F5 flips Ethan's friend between FOLLOWING you (the start; it walks after you and stops 2 m away) and
-- STAYING PUT (it stops where it stands now). The exe is told with kind 11 "mode:follow" / "mode:stay": once when the key is pressed and again every
-- SEND_EVERY s, like the other friend commands, so a friend that was started later (or an exe that missed one) gets the current choice. A corner of the
-- screen says which one it is and which key flips it. (F7 was the item "Give" key until 13.34.)
-- Nothing here runs unless the friend is the other player (CFG.friend.present()): a real player has no such command.
CFG.friend.mode = {
    hotkey = 0x74, key_name = "F5", key_was_down = false,
    stay = false,                          -- false = it follows you (what the exe starts with), true = it stays where it stands
    told = nil, told_at = -100, SEND_EVERY = 10, sent = 0, presses = 0,
    hint = true,                           -- the corner text
    TEXT_FOLLOW = "Ethan's friend follows you  (F5 = stay put)",
    TEXT_STAY = "Ethan's friend stays put  (F5 = follow you)",
}

-- Choose follow (false) or stay (true) and say so to the exe at once (when the friend is there; update() repeats it).
function CFG.friend.mode.set(stay)
    local M = CFG.friend.mode
    stay = stay == true
    if M.stay ~= stay then say("Ethan's friend: now " .. (stay and "stays put" or "follows you")) end
    M.stay = stay
    M.told = nil -- (so update() sends it on its next look)
end

function CFG.friend.mode.toggle()
    local M = CFG.friend.mode
    M.presses = M.presses + 1
    M.set(not M.stay)
    return M.stay
end

-- Every frame: the key (once per press), and the repeat of the current choice to the exe.
function CFG.friend.mode.update(now)
    local M = CFG.friend.mode
    local okk, down = pcall(function() return reframework:is_key_down(M.hotkey) end)
    down = okk and down == true
    local friend_here = CFG.friend.present() and peer_present(now)
    if down and not M.key_was_down and friend_here then M.toggle() end
    M.key_was_down = down
    if not friend_here then
        M.told = nil -- the friend is not here (the exe is stopped or it is a real player): tell it again when it comes
        return
    end
    local want = M.stay and "stay" or "follow"
    if M.told ~= want or now - M.told_at >= M.SEND_EVERY then
        M.told, M.told_at = want, now
        M.sent = M.sent + 1
        pcall(net_send, CFG.who.BOT_MSG, "mode:" .. want)
    end
end

-- Every frame: the corner text. Top right (the Give hint, the REC line and the chat sit at the left; the lobby message is top left).
function CFG.friend.mode.draw(now)
    local M = CFG.friend.mode
    if not M.hint or not CFG.friend.present() or not peer_present(now) then return end
    local sz = { x = 1920, y = 1080 }
    pcall(function() local d = imgui.get_display_size() if d and d.x and d.x > 100 then sz = d end end)
    local text = M.stay and M.TEXT_STAY or M.TEXT_FOLLOW
    local x = math.max(24, math.floor(sz.x - #text * 8 - 28)) -- (about 8 px a letter, so the longer line still fits)
    pcall(draw.text, text, x, 24, 0xFF00D7FF)
end


-- what it keeps in settings.json (the script writes and reads the whole file; these are the friend's lines, under the same names as before 12.157)
function CFG.friend.settings_out()
    return { friend_my_path = CFG.friend.walk.on, friend_sees_walls = CFG.friend.fight.see_walls, friend_copies_guns = CFG.friend.guns.on, friend_helps = CFG.friend.ai.on, friend_revive = CFG.friend.ai.revive, friend_heal = CFG.friend.ai.heal, friend_heal_below = CFG.friend.ai.below,
        friend_fights = CFG.friend.fight.on, friend_heals_itself = CFG.friend.fight.heal_self, friend_self_below = CFG.friend.fight.heal_below, friend_hurt_pct = CFG.friend.fight.hurt_pct,
        friend_shoot_m = CFG.friend.fight.NEAR_YOU, friend_crouch_lift = CFG.friend.crouch_lift, friend_guard_m = CFG.friend.body.BLOCK_DIST, friend_revive_after_over = CFG.friend.over.on, friend_ground_feet = CFG.friend.ground.on, friend_shot_gap_ms = math.floor(CFG.friend.fight.MIN_GAP * 1000 + 0.5) }
end
function CFG.friend.settings_in(d)
    if type(d.friend_copies_guns) == "boolean" then CFG.friend.guns.on = d.friend_copies_guns end -- (13.69)
    if type(d.friend_my_path) == "boolean" then CFG.friend.walk.on = d.friend_my_path end -- (13.121)
    if type(d.friend_sees_walls) == "boolean" then CFG.friend.fight.see_walls = d.friend_sees_walls end
    if type(d.friend_helps) == "boolean" then CFG.friend.ai.on = d.friend_helps end
    if type(d.friend_revive) == "boolean" then CFG.friend.ai.revive = d.friend_revive end
    if type(d.friend_heal) == "boolean" then CFG.friend.ai.heal = d.friend_heal end
    if type(d.friend_heal_below) == "number" and d.friend_heal_below >= 10 and d.friend_heal_below <= 80 then CFG.friend.ai.below = math.floor(d.friend_heal_below) end
    if type(d.friend_fights) == "boolean" then CFG.friend.fight.on = d.friend_fights end
    if type(d.friend_heals_itself) == "boolean" then CFG.friend.fight.heal_self = d.friend_heals_itself end
    if type(d.friend_self_below) == "number" and d.friend_self_below >= 10 and d.friend_self_below <= 80 then CFG.friend.fight.heal_below = math.floor(d.friend_self_below) end
    if type(d.friend_hurt_pct) == "number" and d.friend_hurt_pct >= 0 and d.friend_hurt_pct <= 30 then CFG.friend.fight.hurt_pct = math.floor(d.friend_hurt_pct) end
    if type(d.friend_revive_after_over) == "boolean" then CFG.friend.over.on = d.friend_revive_after_over end -- (10.9)
    if type(d.friend_ground_feet) == "boolean" then CFG.friend.ground.on = d.friend_ground_feet end -- (10.10)
    do -- (10.9) how near YOU an enemy must be for the friend to shoot it (5 m by default; the 10.8 build shot at 10 m), and how high its crouching body stands
        local FTs = CFG.friend.fight
        if type(d.friend_shoot_m) == "number" and d.friend_shoot_m >= FTs.NEAR_MIN and d.friend_shoot_m <= FTs.NEAR_MAX then FTs.NEAR_YOU = math.floor(d.friend_shoot_m * 2 + 0.5) / 2 end
        if type(d.friend_shot_gap_ms) == "number" and d.friend_shot_gap_ms >= FTs.MIN_GAP_LO * 1000 and d.friend_shot_gap_ms <= FTs.MIN_GAP_HI * 1000 then FTs.MIN_GAP = math.floor(d.friend_shot_gap_ms / 10 + 0.5) / 100 end -- (10.10)
        local FBs = CFG.friend.body
        if type(d.friend_guard_m) == "number" and d.friend_guard_m >= FBs.BLOCK_MIN and d.friend_guard_m <= FBs.BLOCK_MAX then FBs.BLOCK_DIST = math.floor(d.friend_guard_m * 10 + 0.5) / 10 end
        if type(d.friend_crouch_lift) == "number" and d.friend_crouch_lift >= CFG.body.CROUCH_EXTRA_MIN and d.friend_crouch_lift <= CFG.body.CROUCH_EXTRA_TOP then
            CFG.friend.crouch_lift = math.floor(d.friend_crouch_lift * 1000 + 0.5) / 1000
        end
    end
end

-- the choices in "Who I am (character)" (W = CFG.who)
function CFG.friend.who_panel(W)
            if CFG.friend.present() then
                -- (9.33) a test aid: the bot says which character it is, so Mia's and Clancy's bodies can be tried alone
                local bn, bi = { "Says nothing (Ethan's body)" }, 1
                for i, c in ipairs(W.LIST) do
                    bn[#bn + 1] = c.label
                    if W.bot == c.key then bi = i + 1 end
                end
                local cb, ib = imgui.combo("Ethan's friend is", bi, bn)
                if cb and type(ib) == "number" then
                    if ib <= 1 then W.set_bot(nil) elseif W.LIST[ib - 1] then W.set_bot(W.LIST[ib - 1].key) end
                end
                imgui.text("(a test aid: it needs the box above ticked, and 'Real body' on. A character that is not in this scene is made from its files, if the loader below is on.)")
                -- (9.38) what it does with its body: copy me, or one state / animation at a time
                local an, ai = {}, 1
                for i, a in ipairs(W.BOT_ACTS) do
                    an[#an + 1] = a.label
                    if W.bot_act == a.key then ai = i end
                end
                local ca, ia = imgui.combo("Ethan's friend does", ai, an)
                if ca and type(ia) == "number" and W.BOT_ACTS[ia] then
                    W.set_bot_act(W.BOT_ACTS[ia].key)
                end
                imgui.text("(" .. (W.bot_act == "own" and "it acts for itself: it walks after you, faces the way it moves, blocks when an enemy is close and uses its heals on you; none of your poses are copied"
                    or W.bot_act == "copy" and "it shows your pose, your gun and your speed (it follows you or stays put: F5 in the game)" or "one state at a time: pick another to look at the next animation") .. "; needs the exe from 9.38)")
                local okr, br = pcall(function() return CFG.friend.body.report() end)
                if okr and br and br.acting_for_itself then
                    imgui.text(string.format("Its body: %s; %s", br.blocking and "BLOCKING" or "not blocking", tostring(br.enemies)))
                    imgui.text(string.format("It stands on %s (%d points of your trail, %d heights set from the trail, %d from your own floor)",
                        br.floor_y and string.format("y = %.2f", br.floor_y) or "no floor yet", br.trail_points or 0, br.from_trail or 0, br.from_my_floor or 0))
                end
            end
end

-- its test buttons in "Health, downed and revive"
function CFG.friend.health_panel()
    if CFG.friend.present() then -- the pretend player can be told to go down, so a revive can be tried alone
        imgui.text(string.format("Ethan's friend can go down: walk within %.0f m of it and press F8, then stay put for %.0f s (no item needed), or use a heal from the inventory next to it.",
            pstat.revive_radius, pstat.revive_hold))
        if imgui.button("Ethan's friend: make it go down") then
            net_send(H.BOT_MSG, "down")
            H.note("told Ethan's friend to go down")
        end
        if imgui.button("Ethan's friend: make it get up") then
            net_send(H.BOT_MSG, "up")
            H.note("told Ethan's friend to get up")
        end
        if imgui.button("Ethan's friend: revive it and bring it to me (what happens after a game over)") then
            CFG.friend.over.fire(os.clock(), "the button")
            H.note("told Ethan's friend to revive and come to me")
        end
    end
end

-- its menu
function CFG.friend.panel()
    pcall(CFG.friend.enemy_panel)
    if imgui.tree_node("Ethan's friend (an AI helper you play with alone: no network)") then -- 10.5
        local okf, errf = pcall(function()
            local F = CFG.friend
            local r = F.report()
            imgui.text(F.present() and "Ethan's friend is here." or "It is not here: start re7mp.exe in its \"Ethan's friend (play alone)\" mode. (A real player on the network is not a friend; nothing here applies to them.)")
            imgui.text("What it looks like: the \"Appear as\" box in re7mp.exe. Your own character stays as the game has you.")
            imgui.text("TO GIVE IT SOMETHING: discard ammo or a healing item in your inventory within 3 m of it. It keeps it, also between sessions.")
            imgui.text("A gun it carries is shot with its own kind of ammo (HandgunBullet for a handgun, ShotgunBullet for a shotgun, ...); every shot takes one round out of ITS inventory.")
            if #r.carries == 0 then imgui.text("It carries nothing yet.") end
            local cg, vg = imgui.checkbox("A gun I pick up is unlocked for it too (I keep mine; it needs ammo from me)##friendguns", F.guns.on) -- (13.69)
            if cg and type(vg) == "boolean" then F.guns.on = vg end
            for _, e in ipairs(r.carries) do
                imgui.text(string.format("   %s x%d", e.id, e.count))
                if F.present() and not F.fight.is_gun(e.id) then
                    pcall(imgui.same_line)
                    if imgui.button("Give it back (on the ground)##friendback" .. e.id) then F.give_back(e.id) end
                end
            end
            imgui.text(string.format("Taken so far: %d. Last: %s", r.items_taken, tostring(r.last)))
            local A = F.ai -- (10.6) what it does for you
            imgui.text(string.format("WHAT IT DOES FOR YOU (within %.0f m of you; the distance and the seconds are the revive sliders in the Health section):", pstat.revive_radius))
            local c0, v0 = imgui.checkbox("Ethan's friend helps me (gets me up, heals me)##friendhelps", A.on)
            if c0 and type(v0) == "boolean" then A.on = v0 end
            local c1, v1 = imgui.checkbox(string.format("It gets me up when I am down: it stays within %.0f m for %.0f s, no item is used##friendrevive", pstat.revive_radius, pstat.revive_hold), A.revive)
            if c1 and type(v1) == "boolean" then A.revive = v1 end
            local c2, v2 = imgui.checkbox("It uses a healing item from its own inventory on me when my health is low##friendheal", A.heal)
            if c2 and type(v2) == "boolean" then A.heal = v2 end
            local okb, chb, vb = pcall(imgui.slider_float, "...when my health is at or below (% of my maximum)##friendbelow", A.below, 10, 80)
            if okb and chb and type(vb) == "number" then A.below = math.max(10, math.min(80, math.floor(vb + 0.5))) end
            imgui.text(string.format("An item gives back (estimates from RE7 guides): Herb %d%%, First Aid Med %d%%, Strong First Aid Med %d%% of your maximum health.",
                A.HEAL_PCT.herb, A.HEAL_PCT.med, A.HEAL_PCT.strong))
            local hl = A.carried_heals()
            if #hl == 0 then
                imgui.text("It carries no healing item: discard a Herb or First Aid Med next to it.")
            else
                local t = {}
                for _, e in ipairs(hl) do t[#t + 1] = string.format("%s x%d (%d%%)", e.id, e.count, e.pct) end
                imgui.text("Healing items it carries: " .. table.concat(t, ", "))
            end
            imgui.text("Now: " .. tostring(A.status))
            imgui.text("Last: " .. tostring(A.last))
            imgui.text(string.format("Got me up %d (stopped %d)   healed me %d (stopped %d)   low health with nothing to use %d", A.stats.revives, A.stats.revives_stopped,
                A.stats.heals, A.stats.heals_stopped, A.stats.no_item))
            if imgui.button("Test: drop my health under the heal level now (to see it heal me)##friendlow") then
                local mx = pstat.max or pstat.seen_max
                if pstat.downed then
                    pstat.note("you are down: get up first")
                elseif not pstat.hi or type(mx) ~= "number" or mx <= 0 then
                    pstat.note("your health can't be read, so I can't set it")
                else
                    local pc = math.max(5, A.below - 10)
                    pstat.write_health(math.max(2, mx * pc / 100))
                    pstat.note(string.format("test: your health set to %d%% (the friend helps at %d%% or less)", pc, A.below))
                end
            end
            -- (10.8) the fighting friend
            local T = F.fight
            imgui.text(string.format("WHAT IT DOES FOR ITSELF (it has to act for itself: \"Ethan's friend does\" = acts for itself in Who I am). It shoots enemies it can see within %.1f m of YOU, and any that come close to it or hit it.", T.NEAR_YOU))
            local w1, x1 = imgui.checkbox("It follows the path I walked, steps out of my way and backs off from enemies that come for it (off: straight to me, through walls)##friendpath", F.walk.on)
            if w1 and type(x1) == "boolean" then F.walk.on, F.walk.p = x1, nil end
            local w2, x2 = imgui.checkbox("It does not shoot through walls##friendwalls", T.see_walls)
            if w2 and type(x2) == "boolean" then T.see_walls = x2 end
            imgui.text("   " .. tostring(F.walk.state))
            local f1, g1 = imgui.checkbox("It shoots at enemies near me, with its own guns and ammo (damage by the gun and the scale in the Weapons section)##friendfights", T.on)
            if f1 and type(g1) == "boolean" then T.on = g1 end
            local f2, g2 = imgui.checkbox("It uses a healing item from its own inventory on itself when its health is low##friendselfheal", T.heal_self)
            if f2 and type(g2) == "boolean" then T.heal_self = g2 end
            local oks1, cs1, vs1 = pcall(imgui.slider_float, "...when its own health is at or below (% of its maximum)##friendselfbelow", T.heal_below, 10, 80)
            if oks1 and cs1 and type(vs1) == "number" then T.heal_below = math.max(10, math.min(80, math.floor(vs1 + 0.5))) end
            local oks2, cs2, vs2 = pcall(imgui.slider_float, "A hit takes what that attack really does; this % of its health only when that can't be read (0 = enemies never hurt it)##friendhurt", T.hurt_pct, 0, 30)
            if oks2 and cs2 and type(vs2) == "number" then T.hurt_pct = math.max(0, math.min(30, math.floor(vs2 + 0.5))) end
            local okn, csn, vsn = pcall(imgui.slider_float, "It shoots enemies this close to YOU (m)##friendshootm", T.NEAR_YOU, T.NEAR_MIN, T.NEAR_MAX)
            if okn and csn and type(vsn) == "number" then T.NEAR_YOU = math.max(T.NEAR_MIN, math.min(T.NEAR_MAX, math.floor(vsn * 2 + 0.5) / 2)) end
            local okg, csg, vsg = pcall(imgui.slider_float, "Its shots are at least this far apart (ms; 300 = no gun fires faster than that)##friendgap", T.MIN_GAP * 1000, T.MIN_GAP_LO * 1000, T.MIN_GAP_HI * 1000)
            if okg and csg and type(vsg) == "number" then T.MIN_GAP = math.max(T.MIN_GAP_LO, math.min(T.MIN_GAP_HI, math.floor(vsg / 10 + 0.5) / 100)) end
            local fo, go = imgui.checkbox("After a game over it gets up at full health and comes to me (when the reload has finished; needs the new exe to be put next to me)##friendover", CFG.friend.over.on)
            if fo and type(go) == "boolean" then CFG.friend.over.on = go end
            local okb, csb, vsb = pcall(imgui.slider_float, "It blocks only when an enemy is this close to IT (m; it lets go 0.4 m further)##friendblockm", CFG.friend.body.BLOCK_DIST, CFG.friend.body.BLOCK_MIN, CFG.friend.body.BLOCK_MAX)
            if okb and csb and type(vsb) == "number" then CFG.friend.body.BLOCK_DIST = math.max(CFG.friend.body.BLOCK_MIN, math.min(CFG.friend.body.BLOCK_MAX, math.floor(vsb * 10 + 0.5) / 10)) end
            local fg1, fg2 = imgui.checkbox("Its crouch measures its own feet and keeps them on the floor (the slider below is added on top)##friendground", CFG.friend.ground.on)
            if fg1 and type(fg2) == "boolean" then CFG.friend.ground.on = fg2 end
            do
                local gr = CFG.friend.ground.report()
                imgui.text(string.format("   feet: %s", tostring(gr.now)))
                local R = CFG.friend.body.root
                if R.used > 0 then
                    imgui.text(string.format("   floor under you: read from your own object (the camera is %.2f m above it; %d readings, %d not believable, the guess used for those)", R.last_off or 0, R.reads, R.rejected))
                elseif R.reads > 0 then
                    imgui.text(string.format("   floor under you: your object's height was read %d times but was not believable (the camera %.2f m above it): the camera guess is used", R.reads, R.last_off or 0))
                else
                    imgui.text("   floor under you: your own object could not be read yet: the camera guess is used")
                end
            end
            local okx, cxs, vxs = pcall(imgui.slider_float, "Crouch: stand its body this much higher on top of that (m; negative = lower; if its crouch floats, drag it down, if it sinks, up)##friendcrouch", CFG.friend.crouch_lift, CFG.body.CROUCH_EXTRA_MIN, CFG.body.CROUCH_EXTRA_TOP)
            if okx and cxs and type(vxs) == "number" then CFG.friend.crouch_lift = math.floor(vxs * 1000 + 0.5) / 1000 end
            imgui.text("(it crouches when you crouch. Its own slider: the one in Developer tools > Real body is for the other player's body, whose camera really sinks)")
            local fr = T.report()
            imgui.text(string.format("Now: %s", tostring(fr.state)))
            if fr.target then imgui.text(string.format("   target %s, %.1f m from you, %.1f m from it   (%d in reach)", tostring(fr.target.name), fr.target.metres_from_you, fr.target.metres_from_it, fr.enemies_in_reach)) end
            if fr.weapon then
                imgui.text(string.format("   gun in hand: %s (%s, %d damage a shot before the scale), %d in the magazine%s", fr.weapon.id, fr.weapon.kind, fr.weapon.damage, fr.weapon.rounds_in_magazine, fr.weapon.reloading and ", reloading" or ""))
            elseif #fr.guns == 0 then
                imgui.text("   it has no gun yet: pick one up and it is unlocked for it")
            else
                imgui.text("   it carries a gun but no ammo of its kind: discard some next to it")
            end
            local am = {}
            for fam, n in pairs(fr.ammo) do am[#am + 1] = string.format("%s %d", fam, n) end
            table.sort(am)
            imgui.text("   ammo: " .. (#am > 0 and table.concat(am, ", ") or "none"))
            if fr.health then imgui.text(string.format("   its health: %d / %d (%d%%)%s", math.floor(fr.health.hp), math.floor(fr.health.max), fr.health.percent, fr.health.down and "   DOWN: F8 within 3 m, or a heal" or "")) end
            local st = fr.stats
            imgui.text(string.format("Shots %d (hit %d, not taken %d), damage dealt %d, killed %d, ammo used %d, reloads %d, out of ammo %d times, no gun %d times",
                st.shots, st.hits, st.failed, math.floor(st.damage_dealt), st.kills, st.ammo_used, st.reloads, st.out_of_ammo, st.no_gun))
            imgui.text(string.format("Healed itself %d (stopped %d, nothing to use %d). Enemies hurt it %d times for %d in all; it went down %d times.", st.heals, st.heals_stopped,
                st.no_heal_item, st.hurts, math.floor(st.damage_taken), st.times_down))
            if fr.exe_older_than_10_8 then imgui.text("The exe is older than 10.8: it could not take an exact health, so a heal may not show. Rebuild re7mp.exe.") end
            imgui.text("Last: " .. tostring(fr.last))
            if fr.last_said then imgui.text("It last said: " .. tostring(fr.last_said)) end
            imgui.text("It is hurt only when an enemy swings at it, in reach and turned to it. Standing near one costs nothing.")
            if imgui.button("Test: put a handgun and 30 handgun bullets into its inventory##friendarm") then
                pcall(F.take, "HandgunM19", 1)
                pcall(F.take, "HandgunBullet", 30)
            end
            imgui.same_line()
            if imgui.button("Test: take all its guns and ammo away##friendunarm") then
                F.load()
                local gone = {}
                for id in pairs(F.inv) do
                    if T.ammo_family(id) or T.is_gun(id) then gone[#gone + 1] = id end
                end
                for _, id in ipairs(gone) do F.inv[id] = nil end
                F.save()
                T.weapon = nil
            end
        end)
        if not okf then imgui.text("UI error: " .. tostring(errf)) end
        imgui.tree_pop()
    end
end

-- the enemy it shows: a model picker (was "13." in the developer tools)
function CFG.friend.enemy_panel()
            if imgui.tree_node("13. Ethan's friend's enemy: pick the model it shows (which models work, which I still need to collect)") then
                local M = CFG.bm
                local ok2, err2 = pcall(function()
                    local list = M.list()
                    imgui.text("Ethan's friend's circling enemy is sent by re7mp.exe as Jack Baker (Em3000). Pick any model below and it is drawn as that model instead.")
                    imgui.text("It needs Ethan's friend, 'Show the host's enemies as their real models' ticked, and 'Load models that are not in this scene' ticked (Who I am).")
                    if not CFG.friend.present() then imgui.text("(Ethan's friend is not connected now: the choice is kept for when it is)") end
                    local names, cur = {}, 1
                    local want = M.choice and M.choice:lower() or "em3000"
                    for i, m in ipairs(list) do
                        names[i] = string.format("%s  %s  -  %s", m.name, m.label, (M.verdict(m.fam)))
                        if m.fam == want then cur = i end
                    end
                    local cc, ic = imgui.combo("Model##botmodel", cur, names)
                    if cc and type(ic) == "number" and list[ic] then M.set(list[ic].fam) end
                    if imgui.button("< previous##botprev") then M.step(-1) end
                    pcall(imgui.same_line)
                    if imgui.button("next >##botnext") then M.step(1) end
                    pcall(imgui.same_line)
                    if imgui.button("Make it again##botagain") then M.set(want) end
                    imgui.text("Now: " .. M.last)
                    local rec = CFG.pup.list["Em3000"]
                    if rec then
                        local kids = rec.kids and #rec.kids or 0
                        imgui.text(string.format("    the bot's enemy: %s%s%s", tostring(rec.state), rec.why and (" - " .. tostring(rec.why)) or "",
                            rec.state == "ready" and string.format(" from %s, %s, %d of %s part(s), check: %s", tostring(rec.source), rec.loaded == false and "its mesh is still loading" or "loaded",
                                kids, tostring(rec.expect_parts or "?"), tostring(rec.check_text or "not yet")) or ""))
                    else
                        imgui.text("    the bot's enemy: no model yet (a red box until one is made)")
                    end
                    if imgui.tree_node("All models: collected / files known / what happened##botall") then
                        for _, m in ipairs(list) do
                            local verdict, n, _, known = M.verdict(m.fam)
                            imgui.text(string.format("%s  %s: %s  [collected meshes %d, files known %s]", m.name, m.label, verdict, n, known and "yes" or "no"))
                        end
                        imgui.text("'NOT COLLECTED yet' = stand where that model is and press F11 (Collect model data). The same table is in the debug file as health.model_table")
                        imgui.text("and is kept between sessions in " .. FILES.path("model_status") .. ".")
                        imgui.tree_pop()
                    end
                end)
                if not ok2 then imgui.text("UI error: " .. tostring(err2)) end
                imgui.tree_pop()
            end
end

end
