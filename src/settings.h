// 設定の一覧。settings.ini の読み書きも、右クリックメニューも、すべてこの表から作る。
// 項目を足すときは Cfg に1つ、表に1行足せば、両方に出る
struct Cfg{float scene,palette,shape,cycle,audio, speed,expo,keep,warp,hole,zoom,gravity, count,fps,height,compact, covered,battery,monitor,method,lowmem,lang;};
static Cfg S;
enum Group{TOP,LOOK,LOAD,SYSTEM};
struct Opt{float v;const wchar_t*name;};   // メニューの選択肢。nameが0なら数値をそのまま出す
struct Key{const wchar_t*k;float Cfg::*m;float def,lo,hi;const wchar_t*label,*note;Group g;const Opt*o;int n;const wchar_t*unit;bool restart;};
#define O(name,...) static const Opt name[]={__VA_ARGS__}
O(oScene,{0,L"空洞共振"},{1,L"事象の地平線"},{2,L"網の回廊"},{3,L"年輪の繊維"},{4,L"黒い太陽"},{5,L"火の輪"},{6,L"天球儀"},{7,L"フラクタルの炎"},{8,L"奇妙なアトラクター"},{9,L"極彩の銀河群"});
O(oPal,{0,L"プロファイルの標準"},{1,L"金と紫"},{2,L"氷"},{3,L"火"},{4,L"白黒"},{5,L"翡翠"},{6,L"桜"},{7,L"深海"},{8,L"ネオン"});
O(oCycle,{0,L"変えない"},{1},{5},{15},{30},{60});
O(oAudio,{0,L"反応しない"},{.5f,L"弱い"},{1,L"標準"},{2,L"強い"});
O(oSpeed,{0,L"止める"},{.25f},{.5f},{1},{1.5f},{2},{3},{4});
O(oExpo,{.5f},{.75f},{1},{1.25f},{1.5f},{2},{3});
O(oKeep,{0,L"なし"},{30},{60},{80},{90},{95});
O(oWarp,{0,L"なし"},{.5f},{1},{1.5f},{2},{2.5f});
O(oHole,{.6f},{.7f},{.8f},{.9f},{1},{1.1f},{1.25f});
O(oZoom,{.5f},{.75f},{1},{1.25f},{1.5f},{2},{3},{5},{8});
O(oGrav,{0,L"なし"},{.2f},{.4f},{.7f},{1},{1.2f});
O(oCount,{50},{100},{200},{400},{800},{1200});
O(oFps,{15},{24},{30},{60},{120});
O(oHeight,{720},{1080},{1440},{2160});
O(oMethod,{0,L"自動"},{1,L"DirectComposition"},{2,L"レイヤーウィンドウ"},{3,L"WorkerWの子"},{4,L"従来方式"});
O(oLang,{0,L"自動"},{1,L"日本語"},{2,L"English"});
#undef O
#define N(a) a,(int)(sizeof a/sizeof*a)
// 選択肢が0個で範囲が0〜1の項目は、チェックの入り切りになる
static const Key K[]={
 {L"scene",&Cfg::scene,0,0,9,L"プロファイル",L"プロファイル",TOP,N(oScene)},
 {L"palette",&Cfg::palette,0,0,8,L"配色",L"配色",TOP,N(oPal)},
 {L"shape",&Cfg::shape,4,1,9999,L"形の番号",L"形の番号",TOP,0,0},
 {L"audio",&Cfg::audio,0,0,2,L"音に反応",L"PCで鳴っている音への反応の強さ",TOP,N(oAudio)},
 {L"cycle",&Cfg::cycle,0,0,1440,L"自動で切り替え",L"この分数ごとにプロファイルと形を自動で変える",TOP,N(oCycle),L"分ごと"},
 {L"speed",&Cfg::speed,1,0,4,L"速さ",L"速さ",LOOK,N(oSpeed)},
 {L"brightness",&Cfg::expo,1,.2f,4,L"明るさ",L"明るさ",LOOK,N(oExpo)},
 {L"trails",&Cfg::keep,60,0,97,L"残像",L"残像 (%)",LOOK,N(oKeep),L"%"},
 {L"distortion",&Cfg::warp,1,0,2.5f,L"ゆがみ",L"ゆがみ",LOOK,N(oWarp)},
 {L"cavity",&Cfg::hole,1,.6f,1.25f,L"空洞の大きさ",L"空洞の大きさ",LOOK,N(oHole)},
 {L"zoom",&Cfg::zoom,1,.5f,8,L"拡大",L"拡大",LOOK,N(oZoom)},
 {L"gravity",&Cfg::gravity,.7f,0,1.2f,L"マウスの重力",L"マウスの重力",LOOK,N(oGrav)},
 {L"particles",&Cfg::count,200,10,2000,L"粒子数",L"粒子数 (万)",LOAD,N(oCount),L"万"},
 {L"fps",&Cfg::fps,30,5,240,L"フレームレート",L"1秒あたりの描画回数",LOAD,N(oFps),L" fps"},
 {L"height",&Cfg::height,1440,240,4320,L"解像度 (短辺)",L"描画する短辺の画素数の上限。下げるとVRAMとGPU負荷が減る",LOAD,N(oHeight)},
 {L"compact",&Cfg::compact,0,0,1,L"VRAMを節約する",L"積算用の画像を半分の容量にする。粒子が多いと色や明るさが少し変わる",LOAD,0,0,0,true},
 {L"pause_covered",&Cfg::covered,1,0,1,L"隠れている間は止める",L"全画面や最大化のウィンドウで隠れたら止める",SYSTEM},
 {L"pause_battery",&Cfg::battery,0,0,1,L"バッテリー駆動中は止める",L"バッテリー駆動中は止める",SYSTEM},
 {L"monitor",&Cfg::monitor,0,0,15,L"表示するモニター",L"表示するモニター (0=メイン, 1から順番)",SYSTEM,0,0,0,true},
 {L"method",&Cfg::method,0,0,4,L"表示方式 (壁紙が見えないとき)",L"表示方式",SYSTEM,N(oMethod),0,true},
 {L"lowmem",&Cfg::lowmem,1,0,1,L"ドライバーの補助スレッドを止める",L"ドライバーの補助スレッドを止めてRAMを減らす",SYSTEM,0,0,0,true},
 {L"language",&Cfg::lang,0,0,2,L"言語 / Language",L"言語",SYSTEM,N(oLang)}};
#undef N
static const int NK=sizeof K/sizeof*K;
static bool isSwitch(const Key&k){return !k.o&&k.lo==0&&k.hi==1;}
