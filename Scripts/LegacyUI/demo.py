"""A made-up game state that the original windows show. The Unreal pictures use the same values."""

import engine as native

NAME, GUILD = "Bruno", "Longju"
ITEMS = {  # inventory slot: (vnum, count)
    0: (27002, 200), 1: (27005, 150), 2: (50300, 1), 3: (71084, 24), 4: (19, 1), 10: (11209, 1), 11: (12209, 1), 12: (13009, 1),
    20: (25040, 3), 21: (70102, 7), 22: (28430, 1),
}
EQUIPMENT = {0: 11209, 1: 12209, 2: 15009, 3: 14009, 4: 19, 5: 16009, 6: 17009}
QUESTS = [("The Biologist's request", "Orc Teeth", 7), ("Hunting mission", "Wild Dogs", 12), ("Letter from Octavio", "", 0)]
SKILLS = {1: 19, 2: 10, 3: 5, 4: 1}


def item_names(path):
    """Number and name, separated by a tab."""
    names = {}
    if path:
        with open(path, encoding="cp1252", errors="replace") as file:
            for line in file:
                parts = line.rstrip("\n").split("\t")
                if parts[0].isdigit() and len(parts) > 1:
                    names[int(parts[0])] = parts[1]
    return names


def install(host):
    """Fills the native modules with the example character."""
    modules, engine = host.modules, host.engine
    player, skill, item = modules["player"].__dict__, modules["skill"].__dict__, modules["item"].__dict__
    net, chr_module, quest = modules["net"].__dict__, modules["chr"].__dict__, modules["quest"].__dict__

    def constants(module, names, start=0):
        for value, name in enumerate(names.split(), start):
            module[name] = value

    # Sizes of the original windows (GameType.h).
    player.update(INVENTORY_PAGE_SIZE=45, INVENTORY_PAGE_COUNT=2, INVENTORY_SLOT_COUNT=90, EQUIPMENT_SLOT_START=90,
                  EQUIPMENT_PAGE_COUNT=11, NEW_EQUIPMENT_SLOT_START=109, NEW_EQUIPMENT_SLOT_COUNT=2,
                  DRAGON_SOUL_EQUIPMENT_SLOT_START=122, DRAGON_SOUL_PAGE_SIZE=32, DRAGON_SOUL_PAGE_COUNT=5, DRAGON_SOUL_SLOT_COUNT=1152,
                  DRAGON_SOUL_EQUIPMENT_FIRST_SIZE=6, DRAGON_SOUL_EQUIPMENT_PAGE_COUNT=2, METIN_SOCKET_MAX_NUM=3,
                  ATTRIBUTE_SLOT_MAX_NUM=7, ITEM_MONEY=-1, SKILL_INDEX_RIDING=130, SKILL_INDEX_TONGSOL=121, SKILL_INDEX_FISHING=123,
                  SKILL_INDEX_MINING=124, SKILL_INDEX_MAKING=125, SKILL_INDEX_COMBO=122, SKILL_INDEX_LANGUAGE1=126,
                  SKILL_INDEX_LANGUAGE2=127, SKILL_INDEX_LANGUAGE3=128, SKILL_INDEX_POLYMORPH=129, SKILL_INDEX_SUMMON=131)
    constants(player, "SLOT_TYPE_NONE SLOT_TYPE_INVENTORY SLOT_TYPE_SKILL SLOT_TYPE_EMOTION SLOT_TYPE_SHOP SLOT_TYPE_EXCHANGE_OWNER "
                      "SLOT_TYPE_EXCHANGE_TARGET SLOT_TYPE_QUICK_SLOT SLOT_TYPE_SAFEBOX SLOT_TYPE_PRIVATE_SHOP SLOT_TYPE_MALL "
                      "SLOT_TYPE_DRAGON_SOUL_INVENTORY")
    constants(player, "RESERVED_WINDOW INVENTORY EQUIPMENT SAFEBOX MALL DRAGON_SOUL_INVENTORY GROUND")
    constants(player, "PK_MODE_PEACE PK_MODE_REVENGE PK_MODE_FREE PK_MODE_PROTECT PK_MODE_GUILD PK_MODE_MAX_NUM")
    constants(player, "PARTY_STATE_NORMAL PARTY_STATE_LEADER PARTY_STATE_ATTACKER PARTY_STATE_TANKER PARTY_STATE_BUFFER "
                      "PARTY_STATE_SKILL_MASTER PARTY_STATE_BERSERKER PARTY_STATE_DEFENDER PARTY_STATE_MAX_NUM")
    constants(player, "METIN_SOCKET_TYPE_NONE METIN_SOCKET_TYPE_SILVER METIN_SOCKET_TYPE_GOLD")
    constants(player, "SKILL_GRADE_NORMAL SKILL_GRADE_MASTER SKILL_GRADE_GRAND_MASTER SKILL_GRADE_PERFECT_MASTER")
    constants(player, "EMOTION_CLAP EMOTION_CONGRATULATION EMOTION_FORGIVE EMOTION_ANGRY EMOTION_ATTRACTIVE EMOTION_SAD EMOTION_SHY "
                      "EMOTION_CHEERUP EMOTION_BANTER EMOTION_JOY EMOTION_CHEERS_1 EMOTION_CHEERS_2 EMOTION_DANCE_1 EMOTION_DANCE_2 "
                      "EMOTION_DANCE_3 EMOTION_DANCE_4 EMOTION_DANCE_5 EMOTION_DANCE_6", 1)
    constants(player, "EMOTION_KISS EMOTION_FRENCH_KISS EMOTION_SLAP", 51)

    status = {}
    for index, (name, value) in enumerate(dict(
            LEVEL=35, HP=2350, MAX_HP=3120, SP=640, MAX_SP=800, ST=68, DX=30, HT=52, IQ=4, EXP=4350000, NEXT_EXP=8250000, STAT=3,
            SKILL_ACTIVE=2, SKILL_SUPPORT=0, SKILL_HORSE=1, ATT_MIN=210, ATT_MAX=248, ATT_BONUS=0, ATTACKER_BONUS=0, ATT_POWER=230,
            MAG_ATT=80, MIN_MAGIC_WEP=12, MAX_MAGIC_WEP=18, DEF_GRADE=182, DEF_BONUS=0, MAG_DEF=24, ATT_SPEED=128, MOVING_SPEED=150,
            CASTING_SPEED=100, EVADE_RATE=22, STAMINA=700, MAX_STAMINA=1000, ELK=1234567, HP_RECOVERY=0, SP_RECOVERY=0,
            PARTY_ATT_GRADE=0, ENERGY=0, ENERGY_END_TIME=0, STAT_RESET_COUNT=0).items(), 1):
        player[name] = index
        status[index] = value
    slots = {}
    player.update(
        GetStatus=lambda point: status.get(point, 0), GetEXP=lambda: 4350000, GetName=lambda: NAME, GetMainCharacterName=lambda: NAME,
        GetGuildName=lambda: GUILD, GetGuildID=lambda: 1, GetAlignmentData=lambda: (8500, 2), GetMoney=lambda: 1234567, GetElk=lambda: 1234567,
        GetMainCharacterIndex=lambda: 1, GetPlayTime=lambda: 5000, GetPKMode=lambda: 0, IsPartyLeader=lambda *_: True,
        SetSkill=lambda slot, index: slots.__setitem__(slot, index), GetSkillIndex=lambda slot: slots.get(slot, 0),
        GetSkillSlotIndex=lambda index: next((slot for slot, skill_index in slots.items() if skill_index == index), 0),
        GetSkillLevel=lambda slot: SKILLS.get(slots.get(slot), 0), GetSkillGrade=lambda slot: 0,
        GetSkillCurrentEfficientPercentage=lambda *_: 0.5, GetSkillNextEfficientPercentage=lambda *_: 0.55, IsSkillActive=lambda *_: False,
        IsActivatedMallWindow=lambda *_: False, GetQuickPage=lambda: 0, CheckAffect=lambda *_: False)

    player["GetMainCharacterPosition"] = lambda: (46900, 96400, 0)
    player["GetEmotionIconImage"] = lambda index: engine.images.get(host.load("emotion").ICON_DICT.get(index, "")) or 0

    quick = {0: (1, 0), 1: (1, 1), 2: (2, 1), 3: (2, 2), 4: (3, 1)}
    player.update(GetLocalQuickSlot=lambda slot: quick.get(slot, (0, 0)), GetGlobalQuickSlot=lambda slot: quick.get(slot, (0, 0)))

    def cell(args):
        """Functions take (slot) or (window, slot)."""
        window, slot = args if len(args) == 2 else (player["INVENTORY"], args[0])
        if window == player["DRAGON_SOUL_INVENTORY"]:
            return 0, 0
        if slot >= 90:
            return EQUIPMENT.get(slot - 90, 0), 1
        return ITEMS.get(slot, (0, 0))
    player.update(GetItemIndex=lambda *args: cell(args)[0], GetItemCount=lambda *args: cell(args)[1],
                  GetItemMetinSocket=lambda *_: 0, GetItemAttribute=lambda *_: (0, 0), GetItemFlags=lambda *_: 0, GetISellItemPrice=lambda *_: 0,
                  SlotTypeToInvenType=lambda kind: 1, GetItemGrade=lambda vnum: 0, IsValuableItem=lambda *_: False)

    # Items
    names = item_names(getattr(host, "item_names", None))
    current = [0]
    def size(vnum):
        image = host.icon(vnum)
        return (1, max(1, image.height // 32)) if image else (1, 1)
    item.update(SelectItem=lambda vnum: current.__setitem__(0, vnum) or 1, GetIconImage=lambda: host.icon(current[0]),
                GetItemSize=lambda: size(current[0]), GetItemName=lambda: names.get(current[0], "Item %d" % current[0]),
                GetIconImageFileName=lambda: host.icons.get(current[0], ""), GetItemDescription=lambda: "", GetItemSummary=lambda: "",
                GetLimit=lambda *_: (0, 0), GetAffect=lambda *_: (0, 0), IsAntiFlag=lambda *_: False, IsFlag=lambda *_: False,
                IsWearableFlag=lambda *_: False, GetSocket=lambda *_: 0, GetValue=lambda *_: 0, GetItemType=lambda: 0, GetItemSubType=lambda: 0,
                COSTUME_SLOT_START=109, COSTUME_SLOT_COUNT=2, COSTUME_SLOT_BODY=109, COSTUME_SLOT_HAIR=110, EQUIPMENT_RING1=111,
                EQUIPMENT_RING2=112, EQUIPMENT_BELT=113, BELT_INVENTORY_SLOT_START=234, BELT_INVENTORY_SLOT_COUNT=16,
                BELT_INVENTORY_SLOT_END=250, LIMIT_MAX_NUM=2, ITEM_APPLY_MAX_NUM=3)

    # Skills
    icons, titles, limits, folders = {}, {}, {}, {"WARRIOR": "warrior", "ASSASSIN": "assassin", "SURA": "sura", "SHAMAN": "shaman"}
    for line in host.text(host.locale + "/skilldesc.txt").split("\n"):
        parts = line.split("\t")
        if len(parts) < 13 or not parts[0].isdigit():
            continue
        index, job = int(parts[0]), parts[1].strip()
        titles[index] = parts[2].strip()
        folder = folders.get(job, {"SUPPORT": "common/support", "HORSE": "common/horse", "GUILD": "common/guild"}.get(job, "common/support"))
        icons[index] = "d:/ymir work/ui/skill/%s/%s" % (folder, parts[12].strip())
    def skill_icon(index, grade=0):
        base = icons.get(index)
        if not base:
            return None
        graded = base + "_%02d.sub" % (min(grade, 2) + 1)
        return engine.images.get(graded if host.files.find(graded, quiet=True) else base + ".sub")
    skill.update(SKILL_TYPE_NONE=0, SKILL_TYPE_ACTIVE=1, SKILL_TYPE_SUPPORT=2, SKILL_TYPE_GUILD=3, SKILL_TYPE_HORSE=4,
                 SKILL_GRADE_COUNT=3, SKILL_GRADE_STEP_COUNT=25, SKILL_EFFECT_COUNT=3, SKILL_GRADE_GAP=100, ACTIVE_SKILL_START=1,
                 GetIconImage=skill_icon, GetIconImageNew=skill_icon, GetSkillName=lambda index, *_: titles.get(index, ""),
                 GetSkillType=lambda index: 1 if index < 121 else (4 if index >= 137 else 2), GetSkillMaxLevel=lambda index: 40,
                 GetSkillLevelUpPoint=lambda index: 1, GetSkillLevelLimit=lambda index: 5, CanLevelUpSkill=lambda *_: True,
                 CanUseSkill=lambda index: 0 < index < 121 or index in (137, 138, 139), IsToggleSkill=lambda index: False,
                 CheckRequirementSueccess=lambda *_: True, GetSkillDescription=lambda index: titles.get(index, ""), GetSkillCoolTime=lambda *_: 10,
                 GetSkillConditionDescriptionCount=lambda *_: 0, GetSkillAffectDescriptionCount=lambda *_: 0,
                 GetSkillRequirementData=lambda *_: [], GetSkillNeedSP=lambda *_: 60, IsStandingSkill=lambda *_: False)

    net.update(GetMainActorRace=lambda: 0, GetMainActorSkillGroup=lambda: 1, GetMainActorEmpire=lambda: 1, GetServerInfo=lambda: "Longju, CH1",
               SendChatPacket=lambda *_: None, GetMainActorVID=lambda: 1, IsSelectedEmpire=lambda: True, GetEmpireID=lambda: 1, GetFieldMusicFileName=lambda: "",
               GetFieldMusicVolume=lambda: 0, GetLoginID=lambda: "bruno")
    chr_module.update(PLAYER_NAME_MAX_LEN=24, RaceToJob=lambda race: race % 4, RaceToSex=lambda race: race in (0, 2, 5, 7),
                      JOB_WARRIOR=0, JOB_ASSASSIN=1, JOB_SURA=2, JOB_SHAMAN=3, GetNameByVID=lambda vid: "Wild Dog" if vid == 2 else NAME,
                      HasInstance=lambda *_: True, IsEnemy=lambda vid: vid == 2, INSTANCE_TYPE_PLAYER=0, INSTANCE_TYPE_ENEMY=1, GetInstanceType=lambda vid: 1 if vid == 2 else 0)
    modules["nonplayer"].__dict__.update(GetLevelByVID=lambda vid: 12, GetGradeByVID=lambda vid: 0, GetMonsterName=lambda vnum: "Monster",
                                         GetEventType=lambda *_: 0)
    modules["guild"].__dict__.update(IsGuildEnable=lambda: True, GetGuildName=lambda *_: GUILD, GetGuildMasterName=lambda: NAME, GetGuildLevel=lambda: 7,
        GetGuildExperience=lambda: (12000, 8000), GetGuildMemberCount=lambda: (3, 46), GetGuildMemberLevelSummary=lambda: 104, GetGuildMemberLevelAverage=lambda: 34.7,
        GetGuildMoney=lambda: 250000, HasGuildLand=lambda: False, GetEnemyGuildName=lambda *_: "", MainPlayerHasAuthority=lambda *_: True, GetGuildID=lambda: 1,
        IsMember=lambda *_: False, GetGuildBoardCommentCount=lambda: 2, GetGuildBoardCommentData=lambda index: (index, ("Bruno", "Giulia")[index], ("Castle war tonight at nine", "I will be there!")[index]),
        GetMemberCount=lambda: 3, GetMemberData=lambda index: (index + 1, ("Bruno", "Giulia", "Marco")[index], (1, 2, 15)[index], (0, 7, 2)[index], (35, 31, 38)[index], (12000, 4500, 0)[index], 1) if index < 3 else (-1,) * 7,
        GetGradeNumber=lambda *_: 15, GetGradeName=lambda index: ("Leader", "Officer")[index - 1] if index < 3 else "Member", GetGradeData=lambda index: (("Leader", "Officer")[index - 1] if index < 3 else "Member", 15 if index == 1 else 1),
        GetDragonPowerPoint=lambda: (600, 1000), GetGuildSkillPoint=lambda: 2, GetSkillLevel=lambda *_: 1, GetSkillIndex=lambda slot: 151 + slot, GetSkillMaxLevel=lambda *_: 7,
        IsMemberByName=lambda *_: False, GUILD_SKILL_DRAGON_BLOOD=152, ENEMY_GUILD_SLOT_MAX_COUNT=6, AUTH_ADD_MEMBER=1, AUTH_REMOVE_MEMBER=2, AUTH_NOTICE=4, AUTH_SKILL=8)
    quest.update(QUEST_MAX_NUM=5, GetQuestCount=lambda: len(QUESTS), GetQuestIndex=lambda index: index,
                 GetQuestData=lambda index: (QUESTS[index][0], engine.images.get("season1/icon/scroll_close.tga"), QUESTS[index][1], QUESTS[index][2]),
                 GetQuestLastTime=lambda index: ("Time left", 3700 if index == 1 else 0), GetQuestCounterData=lambda index: QUESTS[index][1:])
    messenger = modules["messenger"].__dict__
    messenger.update(RefreshGuildMember=lambda: None, SetMessengerHandler=lambda *_: None, IsFriendByName=lambda *_: False)
    modules["shop"].__dict__.update(
        SHOP_SLOT_COUNT=40, SHOP_COIN_TYPE_GOLD=0, SHOP_COIN_TYPE_SECONDARY_COIN=1, IsOpen=lambda: True, IsPrivateShop=lambda: False, IsMainPlayerPrivateShop=lambda: False, GetTabCount=lambda: 1,
        GetTabName=lambda *_: "", GetTabCoinType=lambda *_: 0, GetItemID=lambda slot: {0: 27001, 1: 27004, 2: 70038, 5: 10, 6: 3000, 20: 11200}.get(slot, 0),
        GetItemCount=lambda slot: 1, GetItemPrice=lambda slot: 1000)
    modules["exchange"].__dict__.update(EXCHANGE_ITEM_MAX_NUM=12, GetElkFromSelf=lambda: 50000, GetElkFromTarget=lambda: 0, GetAcceptFromSelf=lambda: False,
        GetAcceptFromTarget=lambda: False, GetNameFromTarget=lambda: "Giulia", GetItemVnumFromSelf=lambda slot: 27002 if slot == 0 else 0,
        GetItemCountFromSelf=lambda slot: 20, GetItemVnumFromTarget=lambda slot: 0, GetItemCountFromTarget=lambda slot: 0, isTrading=lambda: True)
    modules["safebox"].__dict__.update(SAFEBOX_SLOT_X_COUNT=5, SAFEBOX_SLOT_Y_COUNT=9, SAFEBOX_PAGE_SIZE=45, GetCurrentSafeboxSize=lambda: 45, GetItemID=lambda *_: 0, GetMoney=lambda: 0, GetCurrentMallSize=lambda: 45, GetMallItemID=lambda *_: 0)
    system = modules["systemSetting"].__dict__
    system.update(GetWidth=lambda: engine.width, GetHeight=lambda: engine.height, GetMusicVolume=lambda: 0.6, GetSoundVolume=lambda: 3, IsAlwaysShowName=lambda: True, IsShowDamage=lambda: True,
                  IsViewChat=lambda: True, IsShowSalesText=lambda: True, GetIDName=lambda *_: "", IsSaveID=lambda: False, GetShadowLevel=lambda: 3, IsNoSoundCard=lambda: False, IsSoftwareTiling=lambda: 0, IsUseDefaultIME=lambda: False)
    chat = modules["chat"].__dict__
    constants(chat, "CHAT_TYPE_TALKING CHAT_TYPE_INFO CHAT_TYPE_NOTICE CHAT_TYPE_PARTY CHAT_TYPE_GUILD CHAT_TYPE_COMMAND CHAT_TYPE_SHOUT CHAT_TYPE_WHISPER CHAT_TYPE_BIG_NOTICE CHAT_TYPE_MAX_NUM")
    chat.update(CHAT_SET_CHAT_WINDOW=0, CHAT_SET_LOG_WINDOW=1, BOARD_STATE_VIEW=0, BOARD_STATE_EDIT=1, BOARD_STATE_LOG=2, GetVisibleLineCount=lambda *_: 5, GetLineCount=lambda *_: 0,
                GetWhisperLineCount=lambda *_: 0)
    modules["miniMap"].__dict__.update(GetInfo=lambda *_: (False, "", 0, 0, 0), GetAtlasInfo=lambda *_: (False, "", 0, 0, 0, 0), GetAtlasSize=lambda: (False, 256, 256), isAtlas=lambda: False)
    modules["background"].__dict__.update(GetCurrentMapName=lambda: "metin2_map_a1")
