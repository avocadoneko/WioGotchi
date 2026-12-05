"""Compose screenshots rendered from the exact firmware drawing functions (Pillow)."""
import argparse
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--font")
parser.add_argument("--controls-only", action="store_true", help="Render the overview and current controls only")
args = parser.parse_args()
font = ImageFont.truetype(args.font, 22) if args.font else ImageFont.load_default()


def screenshot(name):
    return Image.open(ROOT / ("build/gopher-" + name + ".ppm")).convert("RGB")


def sheet(items, columns, scale, path):
    width, height = 320 * scale + 12, 240 * scale + 42
    result = Image.new("RGB", (columns * width, ((len(items) + columns - 1) // columns) * height), "#fff9e4")
    draw = ImageDraw.Draw(result)
    for index, (name, label) in enumerate(items):
        x, y = (index % columns) * width, (index // columns) * height
        draw.text((x + 10, y + 5), label, fill="#274254", font=font)
        result.paste(screenshot(name).resize((320 * scale, 240 * scale), Image.Resampling.NEAREST), (x + 6, y + 34))
    result.save(ROOT / path)


sheet([(name, label) for name, label in [("room", "へや"), ("menu", "おせわ"), ("status", "じょうたい"),
       ("balance", "バランス"), ("debug", "たいじ"), ("visit", "こうりゅう")]]
      if args.font else [(name, name) for name in ["room", "menu", "status", "balance", "debug", "visit"]],
      3, 2, "preview.png")
sheet([("room","へや"),("menu-back","もどる"),("name-setup","なまえ"),
       ("clock-setting","とけい"),("visit-host","こうりゅう"),("admin-forecast-0","かんり")]
      if args.font else [(name,name) for name in ["room","menu-back","name-setup","clock-setting","visit-host","admin-forecast-0"]],
      3, 2, "docs/gopher-controls.png")
sheet([("form-3","へや"),("status","ようす"),("menu","おせわ"),("angel","おわかれ")],2,2,"docs/gopher-home-controls.png")
sheet([("menu","おせわ"),("menu-more","そのた")],2,2,"docs/gopher-menus.png")
status_frames=[screenshot(prefix+str(i)).resize((640,480),Image.Resampling.NEAREST) for prefix in ["status-slide-","status-close-"] for i in range(11)]
status_frames[0].save(ROOT/"docs/gopher-status-slide.gif",save_all=True,append_images=status_frames[1:],duration=([33]*10+[600])*2,loop=0)
menu_frames=[screenshot("menu-slide-"+direction+"-"+str(i)).resize((640,480),Image.Resampling.NEAREST) for direction in ["right","left"] for i in range(11)]
menu_frames[0].save(ROOT/"docs/gopher-menu-slide.gif",save_all=True,append_images=menu_frames[1:],duration=([33]*10+[600])*2,loop=0)
if args.controls_only:
    print("Rendered overview and joystick controls")
    raise SystemExit(0)

forms = ["まるゴーファー", "やるきゴーファー", "ハッピーゴーファー", "でれゴーファー",
         "おしゃゴーファー", "うとゴーファー", "ぼさゴーファー", "ドラゴーファー"]
sheet([("form-" + str(i), forms[i] if args.font else "Form " + str(i + 1)) for i in range(8)],
      4, 1, "docs/gopher-forms.png")
screenshot("room").resize((960, 720), Image.Resampling.NEAREST).save(ROOT / "docs/gopher-room.png")
sheet([(name,label) for name,label in [("room","へや"),("snack","おやつ"),
       ("petting","なでる"),("debug","たいじ")]] if args.font else
      [(name,name) for name in ["room","snack","petting","debug"]],
      2, 2, "docs/gopher-play.png")
onboarding = [("prologue-0", "01 帰宅"), ("prologue-1", "02 たまご"),
              ("name-setup", "03 ユーザー名"), ("clock-setup", "04 時計合わせ"),
              ("promise", "05 睡眠の約束"), ("sleep-setup", "06 寝る・起きる時刻"),
              ("first-room", "07 最初の部屋"), ("name", "設定から名前を変更")]
sheet(onboarding if args.font else [(name, name) for name, _ in onboarding], 2, 2, "docs/gopher-onboarding.png")
sheet([(name,label) for name,label in [("prologue-1","たまご"),("menu","おせわ"),
       ("snack","おやつ"),("night","おやすみ")]] if args.font else
      [(name,name) for name in ["prologue-1","menu","snack","night"]],
      2, 2, "docs/gopher-updates.png")
sheet([(name,label) for name,label in [("credits-0","せいさくしゃ"),
       ("credits-1","げんさくしゃ"),("credits-2","Assets")]] if args.font else
      [(name,name) for name in ["credits-0","credits-1","credits-2"]],
      3, 2, "docs/gopher-credits.png")
sheet([("form-3","へや"),("status","じょうたい")],2,2,"docs/gopher-status.png")
sheet([("visit-guest","訪問する側の端末"),("visit-host","迎える側の端末")],2,2,"docs/gopher-visiting.png")
sheet([("visit-host","迎える側"),("visit-farewell","またねの確認"),
       ("visit-guest-menu","外出中のそのた"),("visit-host-menu","迎える側のそのた")],2,2,"docs/gopher-visiting-controls.png")
sheet([("status-eighths-"+str(i),str(i)+" / 8") for i in [1,3,5,7]],2,2,"docs/gopher-status-eighths.png")
sheet([("clock-setting","せっていから とけいあわせ"),("clock-required","とけいが うしなわれた きどうじ")],2,2,"docs/gopher-clock.png")
sheet([("fly-art-0","ハエ・はねをひらく"),("fly-art-1","ハエ・はばたく"),("debug","たいじ")],3,2,"docs/gopher-fly.png")
sheet([("fly-result-0","ミス"),("fly-result-1","じかんぎれ"),("fly-result-2","1ぴき たいじ！"),("fly-result-3","2ひき たいじ！")],2,2,"docs/gopher-fly-results.png")
sheet([("sick-"+str(row),"ベビゴーファー" if row==0 else forms[row-1]) for row in range(9)],3,1,"docs/gopher-sick.png")
sheet([("room-light-"+str(hour),str(hour)+":00") for hour in [8,12,16,17,18,19]],3,2,"docs/gopher-room-light.png")
sheet([("bug-growth-"+str(count),str(count)+"匹") for count in [1,2,3]],3,2,"docs/gopher-bug-growth.png")
sick_frames=[]
for index in range(60):
    frame=Image.new("RGB",(640,240))
    for column in range(2): frame.paste(screenshot("sick-motion-"+str(column)+"-"+str(index)),(column*320,0))
    sick_frames.append(frame.resize((1280,480),Image.Resampling.NEAREST))
sick_frames[0].save(ROOT/"docs/gopher-sick-motion.gif",save_all=True,append_images=sick_frames[1:],duration=80,loop=0)
sheet([("room-light-8","朝の部屋"),("visit-guest","おでかけ中"),("visit-host","訪問先"),("bug-growth-1","はじめは1匹")],2,2,"docs/gopher-latest.png")
fly_frames=[screenshot("fly-game-"+str(i)).resize((960,720),Image.Resampling.NEAREST) for i in range(100)]
fly_frames[0].save(ROOT/"docs/gopher-fly-game.gif",save_all=True,append_images=fly_frames[1:],duration=80,loop=0)
sheet([("angel","おわかれ")],1,2,"docs/gopher-angel.png")
sheet([("angel","みおくる"),("next-egg","すぐに つぎのたまご")],2,2,"docs/gopher-next-generation.png")
sheet([("sprite-"+str(row)+"-0", "") for row in range(9)],3,1,"docs/gopher-characters.png")
sheet([("newborn","うまれたとき"),("poop-6","ベビー・6こ"),
       ("poop-adult","おとな・48こ"),("poop-432","432こ")],2,2,"docs/gopher-care-pace.png")
sheet([("poop-6","うんちのようす"),("poop-next","そうじのあとは ちがうばしょ"),
       ("menu","モップのアイコン"),("clean","モップで おそうじ")],2,2,"docs/gopher-cleaning.png")
sheet([("awake-baby","ベビー・おきているとき"),("sleeping-baby","ベビー・おやすみ"),
       ("awake-adult","おとな・おきているとき"),("sleeping-adult","おとな・おやすみ")],2,2,"docs/gopher-sleep-size.png")
sleeping=[]
for index in range(80):
    frame=Image.new("RGB",(640,240))
    for column,label in enumerate(["baby","adult"]):
        frame.paste(screenshot("sleep-motion-"+label+"-"+str(index)),(column*320,0))
    sleeping.append(frame.resize((1280,480),Image.Resampling.NEAREST))
sleeping[0].save(ROOT/"docs/gopher-sleep-motion.gif",save_all=True,append_images=sleeping[1:],duration=80,loop=0)
sheet([("settings","せっていから センサーへ"),("sensors","うごき・あかるさ・おと"),
       ("motion-record","そだったあいだの うごき"),("sensors-unavailable","センサーが よめないとき")],2,2,"docs/gopher-sensors.png")
screenshot("sensors").resize((960,720),Image.Resampling.NEAREST).save(ROOT/"docs/gopher-sensors-live.png")
sheet([("balance-count-baby-3","ベビー・ゲーム画面で 3・2・1"),("balance-count-adult-3","おとな・ゲーム画面で 3・2・1"),
       ("balance-row-0-2","ベビー・かたむいても あしもとをそろえる"),("balance-row-1-0","おとな・かたむいても あしもとをそろえる")],2,2,"docs/gopher-balance.png")
sheet([("balance-input-"+str(i),label) for i,label in enumerate(["左へかたむける","水平","右へかたむける"])],3,2,"docs/gopher-balance-input.png")
sheet([("balance-remaining-15","のこり15びょう"),("balance-remaining-1","のこり1びょう"),
       ("balance-clear-9","15びょう クリア！"),("balance-failed","とちゅうで おちたとき")],2,2,"docs/gopher-balance-clear.png")
celebration=[screenshot("balance-clear-"+str(index)).resize((960,720),Image.Resampling.NEAREST) for index in range(51)]
celebration[0].save(ROOT/"docs/gopher-balance-clear.gif",save_all=True,append_images=celebration[1:],duration=80,loop=0)
falling=[screenshot("balance-fall-"+str(index)).resize((960,720),Image.Resampling.NEAREST) for index in range(28)]
falling[0].save(ROOT/"docs/gopher-balance-fall.gif",save_all=True,append_images=falling[1:],duration=80,loop=0)
sheet([("balance-sky-"+str(hour)+"-"+str(state),label+suffix)
       for state,suffix in [(1,"・ゲーム中"),(2,"・クリア")]
       for hour,label in [(12,"昼"),(18,"夕方"),(21,"夜")]],3,2,"docs/gopher-balance-sky.png")
night_celebration=[screenshot("balance-night-clear-"+str(index)).resize((960,720),Image.Resampling.NEAREST) for index in range(51)]
night_celebration[0].save(ROOT/"docs/gopher-balance-night-clear.gif",save_all=True,append_images=night_celebration[1:],duration=80,loop=0)
roaming=[]
for index in range(120):
    frame=Image.new("RGB",(640,240))
    for column,label in enumerate(["baby","adult"]):
        frame.paste(screenshot("wander-"+label+"-"+str(index)),(column*320,0))
    roaming.append(frame.resize((1280,480),Image.Resampling.NEAREST))
roaming[0].save(ROOT/"docs/gopher-room-motion.gif",save_all=True,append_images=roaming[1:],duration=160,loop=0)
sweeping=[screenshot("sweep-"+str(index)).resize((960,720),Image.Resampling.NEAREST) for index in range(61)]
sweeping[0].save(ROOT/"docs/gopher-cleaning-motion.gif",save_all=True,append_images=sweeping[1:],duration=[600]+[80]*59+[900],loop=0)
frames=[]
for pose in [0,1,0,2,0,3]:
    frame=Image.new("RGB",(960,720),"#f0faff")
    for row in range(9):
        frame.paste(screenshot("sprite-"+str(row)+"-"+str(pose)),((row%3)*320,(row//3)*240))
    frames.append(frame)
frames[0].save(ROOT/"docs/gopher-gestures.gif",save_all=True,append_images=frames[1:],duration=[900,600,600,900,600,1200],loop=0)
sheet([("admin-menu", "せってい・かんり"), ("admin-scores", "点数と抽選確率"), ("admin-forecast-0", "なでた場合の試算"),
       ("admin-records-0", "現在の状態"), ("admin-records-1", "状態の時間記録"), ("admin-records-2", "お世話と活動の記録")],
      3, 2, "docs/gopher-admin.png")
for name in ["admin-scores","admin-forecast-0"]:
    screenshot(name).resize((960,720),Image.Resampling.NEAREST).save(ROOT/f"docs/gopher-{name}.png")
sheet([("souvenir-menu","そのた・おたから"),("souvenir-empty","はじめは空のコレクション"),
       ("souvenir-found","みつけたとき"),("souvenir-inventory","持ち物の一覧"),
       ("souvenir-placement","窓際の場所を選ぶ"),("souvenir-room","3つ飾った部屋")],3,2,"docs/gopher-souvenirs.png")
sheet([("souvenir-crab","かにのて・昼"),("souvenir-crab-night","かにのて・夜")],2,1,"docs/gopher-souvenirs-get.png")
screenshot("souvenir-crab-item").resize((640,480),Image.Resampling.NEAREST).save(ROOT/"docs/gopher-souvenir-crab.png")
sheet([("souvenir-item-"+str(i),"いつでも" if i<8 else ["春","夏","秋","冬"][i-8]) for i in range(12)],
      4,1,"docs/gopher-souvenirs-items.png")
print("Rendered preview.png and docs/gopher-{room,forms,credits,status,admin}.png")
