"""The windows of the original game with their own Python code, filled with the example state of demo.py."""

import demo

SCENES = {}


def scene(function):
    SCENES[function.__name__] = function
    return function


def names():
    return list(SCENES)


def run(host, name, save):
    if not getattr(host, "demo", False):
        demo.install(host)
        host.demo = True
    SCENES[name](host, save)


@scene
def character(host, save):
    window = host.load("uiCharacter").CharacterWindow()
    window.Show()
    window.RefreshStatus(); window.RefreshCharacter(); window.RefreshAlignment(); window.RefreshSkill(); window.RefreshQuest()
    for page in ("STATUS", "SKILL", "EMOTICON", "QUEST"):
        window.SetState(page)
        save("character_" + page.lower(), [window])


@scene
def inventory(host, save):
    window = host.load("uiInventory").InventoryWindow()
    window.Show(); window.RefreshItemSlot(); window.RefreshStatus()
    save("inventory", [window])
    if window.wndCostume:
        save("costume", [window.wndCostume])
    if window.wndBelt:
        save("belt", [window.wndBelt])


@scene
def taskbar(host, save):
    window = host.load("uiTaskBar").TaskBar()
    window.LoadWindow(); window.Show(); window.RefreshStatus(); window.RefreshQuickSlot(); window.RefreshSkill()
    save("taskbar", [window])


@scene
def target(host, save):
    module = host.load("uiTarget")
    board = module.TargetBoard()
    board.SetTargetVID(1000); board.SetTargetName("Giulia"); board.Open(1000, "Giulia")
    save("target_player", [board])
    board = module.TargetBoard()
    board.SetEnemyVID(2); board.SetHP(64); board.Show()
    save("target_mob", [board])


@scene
def minimap(host, save):
    window = host.load("uiMiniMap").MiniMap()
    window.Show()
    save("minimap", [window])


@scene
def chat(host, save):
    module = host.load("uiChat")
    window = module.ChatWindow()
    window.SetSize(600, 0); window.SetPosition(0, 500); window.Show()
    window.OpenChat()
    save("chat_edit", [window])
    log = module.ChatLogWindow()
    log.Open()
    save("chat_log", [log])


@scene
def party(host, save):
    module = host.load("uiParty")
    window = module.PartyWindow()
    for pid, name in ((1, "Bruno"), (2, "Giulia"), (3, "Marco")):
        try:
            window.AddPartyMember(pid, name)
        except TypeError:
            window.AddPartyMember(pid, name, 1, 1)
    window.Show()
    save("party", [window])


@scene
def messenger(host, save):
    window = host.load("uiMessenger").MessengerWindow()
    window.Show()
    save("messenger", [window])


@scene
def whisper(host, save):
    window = host.load("uiWhisper").WhisperDialog(lambda *_: None, lambda *_: None)
    window.LoadDialog(); window.OpenWithTarget("Giulia"); window.Show()
    save("whisper", [window])


@scene
def shop(host, save):
    window = host.load("uiShop").ShopDialog()
    window.LoadDialog(); window.Open(0); window.Refresh()
    save("shop", [window])


@scene
def exchange(host, save):
    window = host.load("uiExchange").ExchangeDialog()
    window.LoadDialog(); window.OpenDialog(); window.Refresh()
    save("exchange", [window])


@scene
def refine(host, save):
    module = host.load("uiRefine")
    window = module.RefineDialogNew()
    window.Open(4, 20, 5000, 80, 0)
    window.AppendMaterial(30053, 2)
    save("refine", [window])


@scene
def guild(host, save):
    window = host.load("uiGuild").GuildWindow()
    window.Show()
    for index, page in enumerate(("GUILD_INFO", "BOARD", "MEMBER", "BASE_INFO", "SKILL", "GRADE")):
        window.SelectPage(page)
        save("guild_" + page.lower(), [window])


@scene
def system(host, save):
    window = host.load("uiSystem").SystemDialog()
    window.LoadDialog(); window.OpenDialog()
    save("system", [window])
    for module, name in (("uiGameOption", "game_options"), ("uiSystemOption", "system_options")):
        try:
            window = host.load(module).OptionDialog()
            window.Show()
            save(name, [window])
        except Exception as error:
            print("%s FAILED %s" % (name, str(error).strip().split("\n")[-1]))


@scene
def restart(host, save):
    window = host.load("uiRestart").RestartDialog()
    window.LoadDialog(); window.OpenDialog()
    save("restart", [window])


@scene
def dialogs(host, save):
    module = host.load("uiCommon")
    window = module.PopupDialog(); window.SetText("Your inventory is full."); window.Open(); save("popup", [window])
    window = module.QuestionDialog(); window.SetText("Do you want to drop this item?"); window.Open(); save("question", [window])
    window = module.InputDialog(); window.SetTitle("Enter a name"); window.Open(); save("input", [window])
    window = module.MoneyInputDialog(); window.SetTitle("Price"); window.Open(); save("money_input", [window])
    window = host.load("uiPickMoney").PickMoneyDialog(); window.LoadDialog(); window.Open(1000); save("pick_money", [window])


@scene
def safebox(host, save):
    module = host.load("uiSafebox")
    window = module.SafeboxWindow(); window.ShowWindow(1); window.Show(); save("safebox", [window])
    window = module.PasswordDialog(); window.ShowDialog(); save("safebox_password", [window])
    window = module.MallWindow(); window.ShowWindow(1); window.Show(); save("mall", [window])


@scene
def private_shop(host, save):
    module = host.load("uiPrivateShopBuilder")
    window = module.PrivateShopBuilder(); window.Open("Potions"); save("private_shop", [window])


@scene
def tooltips(host, save):
    module = host.load("uiToolTip")
    tip = module.ItemToolTip()
    tip.SetInventoryItem(4); tip.Show(); save("tooltip_item", [tip])
    tip = module.SkillToolTip()
    tip.SetSkillNew(1, 1, 0, 19); tip.Show(); save("tooltip_skill", [tip])


@scene
def dragon_soul(host, save):
    module = host.load("uiDragonSoul")
    window = module.DragonSoulWindow(); window.Show(); save("dragon_soul", [window])
    window = module.DragonSoulRefineWindow(); window.Show(); save("dragon_soul_refine", [window])


@scene
def equipment(host, save):
    window = host.load("uiEquipmentDialog").EquipmentDialog()
    window.Open(2); save("equipment", [window])


@scene
def cube(host, save):
    module = host.load("uiCube")
    window = module.CubeWindow(); window.LoadWindow(); window.Open(); save("cube", [window])


@scene
def help(host, save):
    window = host.load("uiHelp").HelpWindow()
    window.LoadDialog(); window.Open(); save("help", [window], False)
