-- Rune tab of the Pet Journal: equip, power up, lock and sell Summoners War style runes. Server module "pbj".
local WHITE = "Interface\\Buttons\\WHITE8X8"
local SETS = { "Energy", "Fatal", "Blade", "Swift", "Focus", "Guard", "Endure", "Shield", "Revenge", "Will", "Nemesis",
    "Vampire", "Destroy", "Despair", "Violent", "Rage", "Fight", "Determination", "Enhance", "Accuracy", "Tolerance",
    "Seal", "Intangible" }
local PIECES = { 2, 4, 2, 4, 2, 2, 2, 2, 2, 2, 2, 4, 2, 4, 4, 4, 2, 2, 2, 2, 2, 2, 1 }
local BONUS = { "Health +5.4%", "Power +12.6%", "Crit +4.3%", "Speed +9%", "Accuracy +7.2%", "Defense +5.4%",
    "Resist +7.2%", "Team shield: 15% of Health for 3 rounds", "15% chance to counterattack",
    "Immune to harmful effects in round 1", "", "Heals 35% of damage dealt", "Hits erode enemy max Health",
    "25% chance to stun on hit", "", "Crit damage +14.4%", "Team Power +2.9%", "Team Defense +2.9%",
    "Team Health +2.9%", "Team Accuracy +3.6%", "Team Resist +3.6%", "15% chance to seal the family passive",
    "Counts toward any set" }
local STATS = { "HP", "HP%", "POW", "POW%", nil, "DEF%", "SPD", "CRI Rate", "CRI Dmg", "RES", "ACC" }
local PERCENT = { [2] = true, [4] = true, [6] = true, [8] = true, [9] = true, [10] = true, [11] = true }
local PREFIX = { "Strong", "Tenacious", "Ferocious", "Powerful", "Sturdy", "Durable", "Quick", "Fatal", "Cruel",
    "Resistant", "Intricate" }
local RARITY = { [0] = "Normal", "Magic", "Rare", "Hero", "Legend" }
local RCOL = { [0] = { 1, 1, 1 }, { 0.12, 1, 0 }, { 0, 0.44, 0.87 }, { 0.64, 0.21, 0.93 }, { 1, 0.5, 0 } }
local RHEX = { [0] = "|cffffffff", "|cff1eff00", "|cff0070dd", "|cffa335ee", "|cffff8000" }
local COST = { 1, 1, 1, 2, 3, 4 }
local TOKEN = { 1, 1, 2, 3, 4, 5 }
local ROWS, ROW_H = 12, 18
local BACKDROP = { bgFile = "Interface\\DialogFrame\\UI-DialogBox-Background-Dark",
    edgeFile = "Interface\\DialogFrame\\UI-DialogBox-Gold-Border", tile = true, tileSize = 32, edgeSize = 16,
    insets = { left = 4, right = 4, top = 4, bottom = 4 } }
local STAT_ROWS = { "Health", "Power", "Speed", "Defense", "Crit chance", "Crit damage", "Accuracy", "Resist" }

local R = { runes = {}, rod = 0, stats = {}, sel = nil, list = {}, synced = false,
    f = { set = 0, slot = 0, grade = 0, rarity = -1, main = 0, sub = 0, subMin = 0, where = 0, locked = 0, sort = 1 } }
local J, pane, drop

local function Num(x) return tonumber(x) or 0 end
local function Tenth(x) return string.format("%.1f", x) end
local function Gain(base, runed)
    if not runed or runed == base then return tostring(base) end
    return base .. " |cff66ff66-> " .. runed .. "|r"
end
local function Bonus(x) return x > 0 and ("|cff66ff66+" .. Tenth(x) .. "%|r") or "0%" end
local function StatValues(p, st)
    if not p then return {} end
    st = st or {}
    local def, crit, cd = st.defense or 0, st.crit or 0, st.critDamage or 0
    local taken = def > 75 and "  |cff999999(capped at 75%)|r" or ""
    return { Gain(p.hp, st.health), Gain(p.dmg, st.power), Gain(p.speed or 0, st.speed), Bonus(def) .. taken,
        Gain("5%", crit > 0 and (Tenth(5 + crit) .. "%") or nil),
        Gain("x2.00", cd > 0 and ("x" .. string.format("%.2f", 2 + cd / 100)) or nil),
        Bonus(st.accuracy or 0), Bonus(st.resist or 0) }
end
local function Rarity(r) return #r.subs end
local function StatText(stat, value)
    return (STATS[stat] or "?") .. " +" .. string.format("%.1f", value / 10) .. (PERCENT[stat] and "%" or "")
end
local function Title(r)
    local t = r.level > 0 and ("+" .. r.level .. " ") or ""
    if r.innate then t = t .. PREFIX[r.innate.stat] .. " " end
    return t .. (SETS[r.set] or "Unknown") .. " Rune (" .. r.slot .. ")"
end
local function Spent(grade, level) return (COST[grade] or 1) * level * (level + 1) / 2 end
local function UpCost(r, to) return Spent(r.grade, to) - Spent(r.grade, r.level) end
local function Refund(r) return math.floor(Spent(r.grade, r.level) * 10 / 100) + (TOKEN[r.grade] or 1) end
local function Stars(r) return string.rep("*", r.grade) end
local function Colored(r) return RHEX[Rarity(r)] .. Title(r) .. "|r" end
local function PetName(id)
    local p = J and J.pets[id]
    return p and p.name or ("pet " .. id)
end

local function Parse(p)
    local f = {}
    for v in p:gmatch("[^,]+") do f[#f + 1] = Num(v) end
    if #f < 23 then return nil end
    local r = { id = f[1], set = f[2], slot = f[3], grade = f[4], level = f[5], main = f[6], mainValue = f[7],
        subs = {}, locked = f[22] == 1, pet = f[23], eff = f[24] or 0 }
    if f[8] > 0 then r.innate = { stat = f[8], value = f[9] } end
    for i = 0, 3 do
        local b = 10 + i * 3
        if f[b + 2] > 0 then r.subs[#r.subs + 1] = { stat = f[b], value = f[b + 1], rolls = f[b + 2] } end
    end
    return r
end

local function ActiveSets(runes)
    local count, wild, out = {}, 0, {}
    for _, r in ipairs(runes) do
        if r.set == 23 then wild = wild + 1 elseif PIECES[r.set] then count[r.set] = (count[r.set] or 0) + 1 end
    end
    for set, n in pairs(count) do
        for _ = 1, math.floor(n / PIECES[set]) do out[#out + 1] = set end
    end
    local ids = {}
    for set in pairs(count) do ids[#ids + 1] = set end
    table.sort(ids)
    for _, size in ipairs({ 4, 2 }) do
        for _, set in ipairs(ids) do
            if wild > 0 and PIECES[set] == size and count[set] % size == size - 1 then
                out[#out + 1] = set; wild = wild - 1
            end
        end
    end
    table.sort(out)
    return out
end

local function Equipped(petId)
    local out = {}
    for _, r in pairs(R.runes) do if r.pet == petId and petId ~= 0 then out[r.slot] = r end end
    return out
end

local FILTERS = {
    { key = "set", label = "Set", max = 23, name = function(v) return v == 0 and "Any set" or SETS[v] end },
    { key = "slot", label = "Slot", max = 6, name = function(v) return v == 0 and "Any slot" or ("Slot " .. v) end },
    { key = "grade", label = "Grade", max = 6,
        name = function(v) return v == 0 and "Any grade" or (v .. "* or better") end },
    { key = "rarity", label = "Rarity", min = -1, max = 4,
        name = function(v) return v < 0 and "Any rarity" or (RARITY[v] .. " or better") end },
    { key = "main", label = "Main", max = 11, skip = 5,
        name = function(v) return v == 0 and "Any main" or STATS[v] end },
    { key = "sub", label = "Substat", max = 11, skip = 5,
        name = function(v) return v == 0 and "Any substat" or STATS[v] end },
    { key = "where", label = "Where", max = 2,
        name = function(v) return ({ [0] = "All", "Unequipped", "Equipped" })[v] end },
    { key = "locked", label = "Locked", max = 2,
        name = function(v) return ({ [0] = "Any lock", "Unlocked", "Locked" })[v] end },
    { key = "sort", label = "Sort", min = 1, max = 5,
        name = function(v) return "Sort: " .. ({ "Newest", "Grade", "Level", "Efficiency", "Set" })[v] end },
}

local function SubValue(r, stat)
    if r.innate and r.innate.stat == stat then return r.innate.value end
    for _, s in ipairs(r.subs) do if s.stat == stat then return s.value end end
    return nil
end

local function Passes(r)
    local f = R.f
    if f.set > 0 and r.set ~= f.set then return false end
    if f.slot > 0 and r.slot ~= f.slot then return false end
    if f.grade > 0 and r.grade < f.grade then return false end
    if f.rarity >= 0 and Rarity(r) < f.rarity then return false end
    if f.main > 0 and r.main ~= f.main then return false end
    if f.sub > 0 then
        local v = SubValue(r, f.sub)
        if not v or v < f.subMin * 10 then return false end
    end
    if f.where == 1 and r.pet ~= 0 then return false end
    if f.where == 2 and r.pet == 0 then return false end
    if f.locked == 1 and r.locked then return false end
    if f.locked == 2 and not r.locked then return false end
    return true
end

local SORTS = {
    function(a, b) return a.id > b.id end,
    function(a, b) if a.grade ~= b.grade then return a.grade > b.grade end return a.id > b.id end,
    function(a, b) if a.level ~= b.level then return a.level > b.level end return a.id > b.id end,
    function(a, b) if a.eff ~= b.eff then return a.eff > b.eff end return a.id > b.id end,
    function(a, b) if a.set ~= b.set then return a.set < b.set end return a.slot < b.slot end,
}

local function Sorted()
    local list = {}
    for _, r in pairs(R.runes) do if Passes(r) then list[#list + 1] = r end end
    table.sort(list, SORTS[R.f.sort] or SORTS[1])
    return list
end

local function Describe(r)
    local lines = { Colored(r), Stars(r) .. "  " .. RARITY[Rarity(r)] .. "  Efficiency " .. r.eff .. "%",
        "|cffffd100" .. StatText(r.main, r.mainValue) .. "|r" }
    if r.innate then lines[#lines + 1] = "|cff88ccff" .. StatText(r.innate.stat, r.innate.value) .. "|r" end
    for _, s in ipairs(r.subs) do
        lines[#lines + 1] = StatText(s.stat, s.value) .. (s.rolls > 1 and ("  |cff999999(x" .. s.rolls .. ")|r") or "")
    end
    lines[#lines + 1] = "|cff999999" .. (PIECES[r.set] or 0) .. " Set: " .. (BONUS[r.set] or "") .. "|r"
    if r.pet ~= 0 then lines[#lines + 1] = "|cff66ff66On " .. PetName(r.pet) .. "|r" end
    if r.locked then lines[#lines + 1] = "|cffff6666Locked|r" end
    return lines
end

local function Tip(owner, r)
    GameTooltip:SetOwner(owner, "ANCHOR_RIGHT")
    for i, line in ipairs(Describe(r)) do
        if i == 1 then GameTooltip:SetText(line) else GameTooltip:AddLine(line, 1, 1, 1) end
    end
    GameTooltip:Show()
end

local function SendSell(ids)
    local chunk = ""
    for _, id in ipairs(ids) do
        local part = (chunk == "" and "" or ";") .. id
        if #chunk + #part > 200 then
            AcoreLib.Send("pbj", "rsell2", chunk); chunk = tostring(id)
        else
            chunk = chunk .. part
        end
    end
    if chunk ~= "" then AcoreLib.Send("pbj", "rsell2", chunk) end
end

local function PowerUp(r, to)
    if r and to > r.level and to <= 15 then AcoreLib.Send("pbj", "rup2", r.id .. "," .. to) end
end

local function NextMilestone(level)
    for _, m in ipairs({ 3, 6, 9, 12, 15 }) do if m > level then return m end end
    return nil
end

local Redraw

local function Build(frame, journal)
    J = journal
    pane = CreateFrame("Frame", nil, frame); pane:SetPoint("TOPLEFT", 296, -62); pane:SetPoint("BOTTOMRIGHT", -20, 16)
    local side = CreateFrame("Frame", nil, frame); side:SetWidth(280)
    side:SetPoint("TOPRIGHT", frame, "TOPLEFT", 6, 0); side:SetPoint("BOTTOMRIGHT", frame, "BOTTOMLEFT", 6, 0)
    side:SetBackdrop(BACKDROP); side:Hide(); pane.side = side
    side.bg = side:CreateTexture(nil, "BACKGROUND"); side.bg:SetPoint("TOPLEFT", 4, -4)
    side.bg:SetPoint("BOTTOMRIGHT", -4, 4); side.bg:SetTexture(WHITE); side.bg:SetVertexColor(0.07, 0.06, 0.05, 0.96)
    pane:SetScript("OnShow", function() side:Show() end)
    pane:SetScript("OnHide", function() side:Hide() end)
    pane.title = side:CreateFontString(nil, "OVERLAY", "GameFontNormalLarge"); pane.title:SetPoint("TOPLEFT", 18, -20)
    pane.title:SetWidth(244); pane.title:SetJustifyH("LEFT")
    pane.rod = side:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall"); pane.rod:SetPoint("TOPLEFT", 18, -44)
    pane.slots = {}
    local slotPositions = {
        {   0, -66 }, -- 1, top
        {  60, -100 }, -- 2, upper right
        {  60, -134 }, -- 3, lower right
        {   0, -168 }, -- 4, bottom
        { -60, -134 }, -- 5, lower left
        { -60, -100 }, -- 6, upper left
    }
    for i, position in ipairs(slotPositions) do
        local b = CreateFrame("Button", nil, side); b:SetSize(114, 32)
        b:SetPoint("TOP", side, "TOP", position[1], position[2])
        b.bg = b:CreateTexture(nil, "BACKGROUND"); b.bg:SetAllPoints(); b.bg:SetTexture(WHITE)
        b.text = b:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall"); b.text:SetAllPoints()
        b:RegisterForClicks("LeftButtonUp", "RightButtonUp")
        b:SetScript("OnClick", function(self, button)
            if not self.rune then return end
            if button == "RightButton" then AcoreLib.Send("pbj", "runequip2", tostring(self.rune.id))
            else R.sel = self.rune.id; Redraw() end
        end)
        b:SetScript("OnEnter", function(self)
            if not self.rune then return end
            Tip(self, self.rune); GameTooltip:AddLine("Right-click to unequip.", 0.6, 0.6, 0.6); GameTooltip:Show()
        end)
        b:SetScript("OnLeave", function() GameTooltip:Hide() end)
        pane.slots[i] = b
    end
    pane.statRows = {}
    for i, label in ipairs(STAT_ROWS) do
        local y = -212 - (i - 1) * 18
        local name = side:CreateFontString(nil, "OVERLAY", "GameFontNormalSmall"); name:SetPoint("TOPLEFT", 18, y)
        name:SetText(label)
        local value = side:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
        value:SetPoint("TOPRIGHT", -18, y); value:SetJustifyH("RIGHT")
        pane.statRows[i] = value
    end
    pane.sets = side:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
    pane.sets:SetPoint("TOPLEFT", 18, -372); pane.sets:SetWidth(244); pane.sets:SetJustifyH("LEFT")
    pane.note = side:CreateFontString(nil, "OVERLAY", "GameFontDisableSmall")
    pane.note:SetPoint("BOTTOMLEFT", 18, 18); pane.note:SetWidth(244); pane.note:SetJustifyH("LEFT")
    pane.note:SetText("Team set bonuses (Fight, Determination, Enhance, Accuracy, Tolerance) apply in battle and "
        .. "are not included here.")

    pane.filters = {}
    for i, def in ipairs(FILTERS) do
        local dd = CreateFrame("Frame", "WotlkRunesFilter" .. i, pane, "UIDropDownMenuTemplate")
        dd:SetPoint("TOPLEFT", -12 + ((i - 1) % 3) * 158, -2 - math.floor((i - 1) / 3) * 28)
        UIDropDownMenu_SetWidth(dd, 120)
        UIDropDownMenu_Initialize(dd, function()
            for v = def.min or 0, def.max do
                if v ~= def.skip then
                    local e = UIDropDownMenu_CreateInfo()
                    e.text = def.name(v); e.checked = R.f[def.key] == v
                    e.func = function() R.f[def.key] = v; CloseDropDownMenus(); Redraw() end
                    UIDropDownMenu_AddButton(e)
                end
            end
        end)
        dd.def = def; pane.filters[i] = dd
    end
    local minLabel = pane:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
    minLabel:SetPoint("TOPLEFT", 6, -92); minLabel:SetText("Substat at least")
    local min = CreateFrame("EditBox", nil, pane, "InputBoxTemplate"); min:SetSize(40, 18); min:SetAutoFocus(false)
    min:SetPoint("LEFT", minLabel, "RIGHT", 10, 0); min:SetText("0")
    min:SetScript("OnTextChanged", function(self) R.f.subMin = Num(self:GetText()); Redraw() end)
    min:SetScript("OnEnterPressed", function(self) self:ClearFocus() end)
    min:SetScript("OnEnter", function(self)
        GameTooltip:SetOwner(self, "ANCHOR_TOP"); GameTooltip:SetText("Minimum value of the Substat filter")
        GameTooltip:Show()
    end)
    min:SetScript("OnLeave", function() GameTooltip:Hide() end)
    local clear = CreateFrame("Button", nil, pane, "UIPanelButtonTemplate"); clear:SetSize(40, 20)
    clear:SetPoint("LEFT", min, "RIGHT", 8, 0); clear:SetText("Clear")
    clear:SetScript("OnClick", function()
        R.f = { set = 0, slot = 0, grade = 0, rarity = -1, main = 0, sub = 0, subMin = 0, where = 0, locked = 0,
            sort = R.f.sort }
        min:SetText("0"); Redraw()
    end)

    local list = CreateFrame("Frame", nil, pane); list:SetPoint("TOPLEFT", 0, -114); list:SetSize(470, ROWS * ROW_H)
    pane.scroll = CreateFrame("ScrollFrame", "WotlkRunesScroll", list, "FauxScrollFrameTemplate")
    pane.scroll:SetAllPoints()
    pane.scroll:SetScript("OnVerticalScroll", function(self, offset)
        FauxScrollFrame_OnVerticalScroll(self, offset, ROW_H, Redraw)
    end)
    pane.rows = {}
    for i = 1, ROWS do
        local row = CreateFrame("Button", nil, list); row:SetSize(450, ROW_H)
        row:SetPoint("TOPLEFT", 4, -(i - 1) * ROW_H)
        row.hl = row:CreateTexture(nil, "BACKGROUND"); row.hl:SetAllPoints(); row.hl:SetTexture(WHITE)
        row.hl:SetVertexColor(1, 0.82, 0, 0.18)
        row.left = row:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall"); row.left:SetPoint("LEFT", 2, 0)
        row.right = row:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall"); row.right:SetPoint("RIGHT", -2, 0)
        row:SetScript("OnClick", function(self) R.sel = self.rune and self.rune.id; Redraw() end)
        row:SetScript("OnEnter", function(self) if self.rune then Tip(self, self.rune) end end)
        row:SetScript("OnLeave", function() GameTooltip:Hide() end)
        pane.rows[i] = row
    end
    pane.empty = list:CreateFontString(nil, "OVERLAY", "GameFontDisable"); pane.empty:SetPoint("CENTER")

    pane.card = pane:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
    pane.card:SetPoint("TOPLEFT", 4, -340); pane.card:SetWidth(250); pane.card:SetJustifyH("LEFT")
    local function Button(label, x, y, width, onClick)
        local b = CreateFrame("Button", nil, pane, "UIPanelButtonTemplate"); b:SetSize(width or 104, 22)
        b:SetPoint("TOPLEFT", x, y); b:SetText(label); b:SetScript("OnClick", onClick); return b
    end
    local function Selected() return R.sel and R.runes[R.sel] end
    pane.up1 = Button("+1", 262, -340, 104, function() local r = Selected(); if r then PowerUp(r, r.level + 1) end end)
    pane.upTo = Button("+3", 368, -340, 104, function()
        local r = Selected(); if r then PowerUp(r, NextMilestone(r.level) or 15) end
    end)
    pane.equip = Button("Equip", 262, -366, 104, function()
        local r = Selected(); if not r then return end
        if r.pet ~= 0 and r.pet == (J.sel or 0) then AcoreLib.Send("pbj", "runequip2", tostring(r.id))
        elseif J.sel and J.pets[J.sel] then AcoreLib.Send("pbj", "requip2", r.id .. "," .. J.sel) end
    end)
    pane.lock = Button("Lock", 368, -366, 104, function()
        local r = Selected(); if r then AcoreLib.Send("pbj", "rlock2", r.id .. "," .. (r.locked and 0 or 1)) end
    end)
    pane.sell = Button("Sell", 262, -392, 104, function()
        local r = Selected(); if r then StaticPopup_Show("WOTLK_RUNES_SELL", "1 rune", Refund(r), { r.id }) end
    end)
    pane.bulk = Button("Sell filtered", 368, -392, 104, function()
        local ids, total = {}, 0
        for _, r in ipairs(R.list) do
            if r.pet == 0 and not r.locked then ids[#ids + 1] = r.id; total = total + Refund(r) end
        end
        if #ids > 0 then StaticPopup_Show("WOTLK_RUNES_SELL", #ids .. " runes", total, ids) end
    end)
    pane:Hide()
    return pane
end

Redraw = function()
    if not pane or not pane:IsShown() then return end
    local petId = J.sel and J.sel > 0 and J.pets[J.sel] and J.sel or nil
    local p = petId and J.pets[petId]
    pane.title:SetText(p and (p.name .. "  |cff999999L" .. p.level .. "|r") or "Select a pet in the list")
    pane.rod:SetText("Runes of Descension: |cffffd100" .. R.rod .. "|r")
    local equipped = Equipped(petId or 0)
    local worn = {}
    for i = 1, 6 do
        local b, r = pane.slots[i], equipped[i]
        b.rune = r; worn[#worn + 1] = r
        if r then
            local c = RCOL[Rarity(r)]
            b.bg:SetVertexColor(c[1] * 0.35, c[2] * 0.35, c[3] * 0.35, 0.9)
            b.text:SetText(string.format("+%d %d* %s\n%s", r.level, r.grade, SETS[r.set] or "Unknown",
                StatText(r.main, r.mainValue)))
        else
            b.bg:SetVertexColor(0.15, 0.15, 0.15, 0.9); b.text:SetText(i .. "\n|cff666666empty|r")
        end
    end
    local values = StatValues(p, petId and R.stats[petId])
    for i, value in ipairs(pane.statRows) do value:SetText(values[i] or "") end
    local sets = {}
    for _, set in ipairs(ActiveSets(worn)) do sets[#sets + 1] = SETS[set] .. " (" .. BONUS[set] .. ")" end
    pane.sets:SetText(#sets > 0 and ("|cffffd100Sets|r\n" .. table.concat(sets, "\n")) or "|cff999999No set bonus|r")

    for _, dd in ipairs(pane.filters) do UIDropDownMenu_SetText(dd, dd.def.name(R.f[dd.def.key])) end
    R.list = Sorted()
    local offset = FauxScrollFrame_GetOffset(pane.scroll)
    FauxScrollFrame_Update(pane.scroll, #R.list, ROWS, ROW_H)
    for i = 1, ROWS do
        local row, r = pane.rows[i], R.list[offset + i]
        row.rune = r
        if r then
            row:Show()
            row.left:SetText(Stars(r) .. " " .. Colored(r) .. "  " .. StatText(r.main, r.mainValue))
            local marks = (r.pet ~= 0 and "|cff66ff66E|r " or "") .. (r.locked and "|cffff6666L|r " or "")
            row.right:SetText(marks .. r.eff .. "%")
            if R.sel == r.id then row.hl:Show() else row.hl:Hide() end
        else
            row:Hide()
        end
    end
    local total = 0; for _ in pairs(R.runes) do total = total + 1 end
    pane.empty:SetText(#R.list > 0 and "" or (total == 0 and "No runes yet. Win wild or boss pet battles to find them."
        or "No rune matches the filters."))

    local r = R.sel and R.runes[R.sel]
    pane.card:SetText(r and table.concat(Describe(r), "\n") or "|cff999999Select a rune to manage it.|r")
    for _, b in ipairs({ pane.up1, pane.upTo, pane.equip, pane.lock, pane.sell }) do
        if r then b:Enable() else b:Disable() end
    end
    if r then
        local nextLevel = NextMilestone(r.level) or 15
        pane.up1:SetText(r.level < 15 and ("+1 (" .. UpCost(r, r.level + 1) .. ")") or "Max level")
        pane.upTo:SetText(r.level < 15 and ("To +" .. nextLevel .. " (" .. UpCost(r, nextLevel) .. ")") or "Max level")
        if r.level >= 15 then pane.up1:Disable(); pane.upTo:Disable() end
        pane.equip:SetText(r.pet ~= 0 and r.pet == (petId or 0) and "Unequip" or "Equip")
        if not petId then pane.equip:Disable() end
        pane.lock:SetText(r.locked and "Unlock" or "Lock")
        pane.sell:SetText("Sell (" .. Refund(r) .. ")")
        if r.locked or r.pet ~= 0 then pane.sell:Disable() end
    end
end

local RefreshDrops
local ResolveDrop
local pendingDrops = {}
local dropUpgrades = {}
local pendingDropSells = {}

ResolveDrop = function(id)
    for index, pendingId in ipairs(pendingDrops) do
        if pendingId == id then table.remove(pendingDrops, index); break end
    end
    if drop then
        drop.pending = pendingDrops
        if #pendingDrops == 0 then drop:Hide() else RefreshDrops() end
    end
end

local function BuildDropCard(index)
    local card = CreateFrame("Frame", nil, drop)
    card:SetSize(244, 330); card:SetPoint("TOPLEFT", 18 + (index - 1) * 254, -42)
    card:SetBackdrop({ bgFile = "Interface\\DialogFrame\\UI-DialogBox-Background-Dark",
        edgeFile = "Interface\\DialogFrame\\UI-DialogBox-Gold-Border", tile = true, tileSize = 32, edgeSize = 12,
        insets = { left = 3, right = 3, top = 3, bottom = 3 } })
    card.text = card:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
    card.text:SetPoint("TOPLEFT", 12, -14); card.text:SetWidth(218); card.text:SetJustifyH("LEFT")
    local function Button(y, title, onClick)
        local button = CreateFrame("Button", nil, card, "UIPanelButtonTemplate")
        button:SetSize(210, 24); button:SetPoint("BOTTOM", 0, y); button:SetText(title)
        button:SetScript("OnClick", onClick)
        return button
    end
    card.id = nil
    card.up = Button(78, "Upgrade", function()
        if not card.rune then return end
        local target = card.rune.level < 9 and 9 or card.rune.level < 12 and 12 or 15
        if PowerUp(card.rune, target) then
            dropUpgrades[card.rune.id] = target
            card.up:Disable()
        end
    end)
    card.sell = Button(46, "Sell", function()
        if card.rune then
            StaticPopup_Show("WOTLK_RUNES_DROP_SELL", Refund(card.rune), nil, card.rune.id)
        end
    end)
    card.keep = Button(14, "Keep", function()
        if card.rune then ResolveDrop(card.rune.id) end
    end)
    return card
end

RefreshDrops = function()
    if not drop then return end
    local count = #drop.pending
    drop.offset = math.min(drop.offset, math.max(1, count - 2))
    drop.page:SetText(count > 0 and ("Runes " .. drop.offset .. "-" .. math.min(count, drop.offset + 2) ..
        " of " .. count) or "No pending runes")
    drop.previous:SetEnabled(drop.offset > 1)
    drop.next:SetEnabled(drop.offset + 2 < count)
    for index = 1, 3 do
        local card = drop.cards[index] or BuildDropCard(index)
        drop.cards[index] = card
        local rune = R.runes[drop.pending[drop.offset + index - 1]]
        if rune then
            card.rune = rune
            card.id = rune.id
            local lines = Describe(rune)
            card.text:SetText(table.concat(lines, "\n"))
            local target = rune.level < 9 and 9 or rune.level < 12 and 12 or 15
            card.up:SetText("To +" .. target .. " (" .. UpCost(rune, target) .. ")")
            card.up:SetShown(rune.level < 15)
            if dropUpgrades[rune.id] then card.up:Disable() else card.up:Enable() end
            card.sell:SetText("Sell (" .. Refund(rune) .. ")")
            card:Show()
        else
            card.rune = nil
            card.id = nil
            card:Hide()
        end
    end
    if count > 0 and not drop.hidden then drop:Show() end
end

local function ShowDrop(r)
    if not drop then
        drop = CreateFrame("Frame", "WotlkRuneDropFrame", UIParent)
        drop:SetSize(780, 420); drop:SetPoint("CENTER", 0, 0); drop:SetFrameStrata("DIALOG")
        drop:SetBackdrop({ bgFile = "Interface\\DialogFrame\\UI-DialogBox-Background-Dark",
            edgeFile = "Interface\\DialogFrame\\UI-DialogBox-Gold-Border", tile = true, tileSize = 32, edgeSize = 16,
            insets = { left = 4, right = 4, top = 4, bottom = 4 } })
        drop.head = drop:CreateFontString(nil, "OVERLAY", "GameFontNormal")
        drop.head:SetPoint("TOP", 0, -12); drop.head:SetText("Choose how to use each rune")
        drop.cards = {}; drop.pending = pendingDrops; drop.offset = 1
        drop.previous = CreateFrame("Button", nil, drop, "UIPanelButtonTemplate")
        drop.previous:SetSize(90, 22); drop.previous:SetPoint("BOTTOMLEFT", 16, 12)
        drop.previous:SetText("Previous")
        drop.previous:SetScript("OnClick", function() drop.offset = math.max(1, drop.offset - 1); RefreshDrops() end)
        drop.next = CreateFrame("Button", nil, drop, "UIPanelButtonTemplate")
        drop.next:SetSize(90, 22); drop.next:SetPoint("BOTTOMRIGHT", -16, 12)
        drop.next:SetText("Next")
        drop.next:SetScript("OnClick", function()
            drop.offset = math.min(math.max(1, #drop.pending - 2), drop.offset + 1); RefreshDrops()
        end)
        drop.page = drop:CreateFontString(nil, "OVERLAY", "GameFontHighlightSmall")
        drop.page:SetPoint("BOTTOM", 0, 17)
        drop.close = CreateFrame("Button", nil, drop, "UIPanelButtonTemplate")
        drop.close:SetSize(100, 22); drop.close:SetPoint("BOTTOM", 0, 12); drop.close:SetText("Close")
        drop.close:SetScript("OnClick", function() drop:Hide() end)
        drop:SetScript("OnHide", function() drop.hidden = true end)
    end
    for _, pendingId in ipairs(pendingDrops) do
        if pendingId == r.id then
            if drop then RefreshDrops() end
            return
        end
    end
    pendingDrops[#pendingDrops + 1] = r.id
    if not drop then return end
    drop.pending = pendingDrops
    drop.hidden = false
    drop.offset = math.max(1, #pendingDrops - 2)
    RefreshDrops()
end

StaticPopupDialogs["WOTLK_RUNES_DROP_SELL"] = {
    text = "Sell this rune for %s Runes of Descension?",
    button1 = YES, button2 = NO, timeout = 0, whileDead = true, hideOnEscape = true,
    OnAccept = function(self, id)
        id = id or self.data
        if not id then return end
        SendSell({ id })
        pendingDropSells[id] = true
    end,
}

StaticPopupDialogs["WOTLK_RUNES_SELL"] = {
    text = "Sell %s for %s Runes of Descension?",
    button1 = YES, button2 = NO, timeout = 0, whileDead = true, hideOnEscape = true,
    OnAccept = function(_, ids) SendSell(ids) end,
}

AcoreLib.On("pbj", "rbegin2", function() R.runes = {}; R.stats = {}; R.syncing = true end)
AcoreLib.On("pbj", "rune2", function(p)
    local r = Parse(p); if not r then return end
    R.runes[r.id] = r
    if dropUpgrades[r.id] and r.level >= dropUpgrades[r.id] then
        dropUpgrades[r.id] = nil
    end
    if not R.syncing then Redraw(); if drop then RefreshDrops() end end
end)
AcoreLib.On("pbj", "rdone2", function()
    R.synced = true; R.syncing = false; Redraw()
    if drop and #pendingDrops > 0 then drop.hidden = false; RefreshDrops(); drop:Show() end
end)
AcoreLib.On("pbj", "rgone2", function(p)
    local id = Num(p); R.runes[id] = nil; dropUpgrades[id] = nil
    if pendingDropSells[id] then
        pendingDropSells[id] = nil
        ResolveDrop(id)
    end
    if R.sel == id then R.sel = nil end
    Redraw()
end)
AcoreLib.On("pbj", "rod2", function(p) R.rod = Num(p); Redraw() end)
AcoreLib.On("pbj", "rstat2", function(p)
    local f = {}
    for v in p:gmatch("[^,]+") do f[#f + 1] = Num(v) end
    if #f < 4 then return end
    R.stats[f[1]] = { health = f[2], power = f[3], speed = f[4], defense = f[5] or 0, crit = f[6] or 0,
        critDamage = f[7] or 0, accuracy = f[8] or 0, resist = f[9] or 0 }
    Redraw()
end)
AcoreLib.On("pbj", "rerr2", function(p)
    local text = ({ Locked = "That rune is locked.", Equipped = "Unequip that rune first.",
        InBattle = "Runes cannot change during a pet battle.", CannotPay = "Not enough Runes of Descension.",
        MaxLevel = "That rune cannot go higher.", NoPet = "Select one of your pets first.",
        NoRune = "That rune no longer exists." })[p] or p
    local failed = false
    if drop then
        for index = 1, 3 do
            local card = drop.cards[index]
            if card and card.id and dropUpgrades[card.id] then
                dropUpgrades[card.id] = nil
                failed = true
                break
            end
        end
    end
    if failed then RefreshDrops() end
    UIErrorsFrame:AddMessage(text, 1, 0.2, 0.2)
end)
AcoreLib.On("pbj", "rdrop2", function(p)
    local r = Parse(p); if not r then return end
    R.runes[r.id] = r; Redraw(); ShowDrop(r)
end)

WotlkRunes = {
    R = R,
    Build = Build,
    Refresh = function() Redraw() end,
    Open = function() AcoreLib.Send("pbj", "runes2", "") end,
    Parse = Parse,
    ActiveSets = ActiveSets,
    Passes = Passes,
}
