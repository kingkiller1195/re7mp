-- (12.158) SAVE FOLDER TEST, for the co-op saves. A small script of its own: put it in reframework/autorun only for the test, then delete it.
-- Steam downloads save files that are taken out of the folder (tested 17 Dec), so swapping files does not work as designed. The engine has a save folder setting
-- (via.storage.saveService.SaveService, set_SaveMountPath: "./win64_save"; set_SaveDirectoryPath is only a placeholder on PC and cannot be set,
-- tried 17 Dec). Question: can the game save into a folder of its own for co-op?
-- Loading this script only READS. The setting changes only when the button is pressed, and it is gone when the game is closed.
local OUT = "re7mp_save_folder_test.json"
local NAME = "via.storage.saveService.SaveService"
local log_lines, original, status = {}, {}, "Nothing changed yet."

local function call(method, ...)
    local args = { ... }
    local ok, r = pcall(function()
        return sdk.call_native_func(sdk.get_native_singleton(NAME), sdk.find_type_definition(NAME), method, table.unpack(args))
    end)
    return ok, r
end
local function text(v)
    if v == nil then return "nil" end
    if type(v) == "userdata" then
        local ok, s = pcall(function() return v:call("ToString()") end)
        return ok and tostring(s) or tostring(v)
    end
    return tostring(v)
end
local READ = { "get_SaveDirectoryPath", "get_SaveMountPath", "get_UserDefineCollectionName", "get_TitleID", "get_SaveServiceSegment", "get_SaveState",
    "get_LastSaveResult", "get_LastErrorCode", "get_LastUpdateSaveFileDetailResult", "get_SaveFileDetailTblEnabled", "getSaveFileDetailTblCount",
    "get_DefaultSlotLast", "get_UseSlotLast", "get_SaveSlotLast", "get_OverrideSaveAccountId" }
local function note(what)
    local e = { at = os.date("%Y-%m-%d %H:%M:%S"), what = what, values = {} }
    for _, m in ipairs(READ) do
        local ok, r = call(m)
        e.values[m] = (ok and "" or "ERROR ") .. text(r)
    end
    log_lines[#log_lines + 1] = e
    pcall(json.dump_file, OUT, log_lines)
    return e.values
end
local function set_folder(path)
    local ok, err = call("set_SaveMountPath", sdk.create_managed_string(path))
    local ok2, now = call("get_SaveMountPath")
    local good = ok and ok2 and text(now) == path
    call("set_SaveFileDetailUpdateRequest", true)  -- the Load screen's list is read again
    status = good and ("The save folder is now: " .. path) or ("It did not change (" .. text(err) .. "), still: " .. text(now))
    note("set to " .. path .. " -> " .. (good and "ok" or "NOT changed"))
end

local first = true
re.on_frame(function()
    if not first then return end
    first = false
    local v = note("loaded (read only)")
    original.path = v.get_SaveMountPath
end)
re.on_draw_ui(function()
    if not imgui.tree_node("re7mp: save folder test") then return end
    local ok, now = call("get_SaveMountPath")
    imgui.text("Save folder: " .. (ok and text(now) or "could not be read"))
    imgui.text(status)
    local p = original.path
    if type(p) == "string" and p ~= "" and p ~= "nil" and not p:find("^ERROR") then
        local body, slash = p:match("^(.-)([/\\]*)$")
        if imgui.button("Use a co-op folder") then set_folder(body .. "_coop" .. slash) end
        if imgui.button("Back to the normal folder") then set_folder(p) end
    else
        imgui.text("The folder is empty or could not be read: nothing can be tried. Please send the file.")
    end
    if imgui.button("Write down the values now") then note("button"); status = "Written to reframework/data/" .. OUT end
    imgui.tree_pop()
end)
