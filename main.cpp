#include "market.h"
#include <shellapi.h>
#pragma comment(lib,"shell32.lib")
constexpr wchar_t developerUrl[]=L"https://t.me/AIGPTMarket";
bool contactHot=false,contactDown=false;
using namespace D2D1;
struct Currency { const wchar_t *code,*ru,*en; };
const Currency currencies[]={
#include "names.inc"
};
bool animate=true,en=false,light=false,online=false;
int ids[2]={0,1},active=0,edit=-1,chooser=-1,first=0,highlight=0;
int contactWidth(){return en?190:222;}
bool onContact(int x,int y){
 return chooser<0&&abs(x-240)<contactWidth()/2&&y>=706&&y<740;
}
float scaleUI=1;
wstring raw=L"10000",amounts[2],unit,source;
vector<int> matches;
HWND field;
WNDPROC previousEdit;
HFONT font;

bool changing=false;
const wchar_t* tr(const wchar_t* ru,const wchar_t* eng){return en?eng:ru;}
wstring name(int i){return tr(currencies[i].ru,currencies[i].en);}
wstring code(int i){return currencies[ids[i]].code;}
wstring number(double v,int places,bool trim=false){
 if(v>0&&v<1)places=min(12,max(places,3-int(floor(log10(v)))));
 wostringstream out;out<<fixed<<setprecision(places)<<v;
 auto s=out.str();
 if(trim&&s.find('.')!=wstring::npos){
  while(s.back()=='0')s.pop_back();
  if(s.back()=='.')s.pop_back();
 }
 auto p=s.find('.');
 if(p==wstring::npos)p=s.size();else if(!en)s[p]=',';
 while(p>3){p-=3;s.insert(p,1,en?L',':L' ');}
 return s;
}
void compute(){
 int origins=0;long long timepoint=LLONG_MAX;online=true;
 auto get=[&](wstring c){
  if(c==L"USD")return 1.;
  auto it=live.find(c);
  bool use=it!=live.end()&&it->second.time>=stamp;
  origins|=use?1:2;online&=use?primaryOK:backupOK;
  timepoint=min(timepoint,use?it->second.time:(long long)stamp);
  return use?it->second.value:rates.at(c);
 };
 double a=get(code(0)),b=get(code(1)),v=wcstod(raw.c_str(),nullptr);
 amounts[active]=raw.empty()?L"":number(v,12,true);
 amounts[1-active]=raw.empty()?L"":number(v*(active?a/b:b/a),2);
 int j=a<=b?0:1;double k=max(a,b)/min(a,b);
 unit=L"1 "+code(j)+L" = "+number(k,k>=1000?2:4)+L" "+code(1-j);
 tm local{};localtime_s(&local,&timepoint);wchar_t date[64]{};
 wcsftime(date,64,tr(L"%d.%m.%Y, %H:%M:%S",L"%m/%d/%Y, %H:%M:%S"),&local);
 source=wstring(origins==1?L"AwesomeAPI":origins==2?L"ExchangeRate.fun":L"AwesomeAPI + ExchangeRate.fun")+L"  ·  "+date;
}
void redraw(){if(!IsIconic(wnd))InvalidateRect(wnd,nullptr,FALSE);}
void theme(){
 SetWindowText(wnd,tr(L"Курс • Конвертер валют",L"Kurs • Currency converter"));
 compute();redraw();
}
ComPtr<ID2D1Factory> factory;
ComPtr<IWICImagingFactory> wic;
ComPtr<IDWriteFactory> writeFactory;
ComPtr<ID2D1HwndRenderTarget> rt;
ComPtr<ID2D1SolidColorBrush> brush;
ComPtr<ID2D1LinearGradientBrush> tint;
ComPtr<ID2D1RoundedRectangleGeometry> mask;
ComPtr<ID2D1Layer> layer;
ComPtr<ID2D1Bitmap> flags[2];
int loaded[]={-1,-1};
map<int,ComPtr<ID2D1Bitmap>> thumbs;
map<int,ComPtr<IDWriteTextFormat>> styles;
const int mint=0x79f3c4,white=0xffffff,navy=0x0d1017;
int bg,fg,dim,accent,pill;
void check(HRESULT h){if(FAILED(h))throw h;}
void reset(){
 flags[0].Reset();flags[1].Reset();loaded[0]=loaded[1]=-1;
 thumbs.clear();tint.Reset();brush.Reset();layer.Reset();rt.Reset();
}
void target(){
 if(rt)return;
 RECT r;GetClientRect(wnd,&r);
 check(factory->CreateHwndRenderTarget(RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT,PixelFormat(),96*scaleUI,96*scaleUI),
  HwndRenderTargetProperties(wnd,SizeU(r.right,r.bottom)),&rt));
 check(rt->CreateSolidColorBrush(ColorF(0u),&brush));
 check(rt->CreateLayer(SizeF(445,280),&layer));
 D2D1_GRADIENT_STOP stops[]={{0,ColorF(0x040b18,.075f)},{.32f,ColorF(0x060b16,.08f)},{.74f,ColorF(0x060b16,.61f)},{1,ColorF(0x080d19,.93f)}};
 ComPtr<ID2D1GradientStopCollection> gs;
 check(rt->CreateGradientStopCollection(stops,4,&gs));
 check(rt->CreateLinearGradientBrush(LinearGradientBrushProperties(Point2F(),Point2F(0,279)),gs.Get(),&tint));
}
ComPtr<ID2D1Bitmap> bitmap(int index,bool mini){
 auto res=FindResource(nullptr,MAKEINTRESOURCE(500+index),RT_RCDATA);
 ComPtr<IStream> stream;
 stream.Attach(SHCreateMemStream((BYTE*)LockResource(LoadResource(nullptr,res)),SizeofResource(nullptr,res)));
 ComPtr<IWICBitmapDecoder> decoder;
 check(wic->CreateDecoderFromStream(stream.Get(),nullptr,WICDecodeMetadataCacheOnDemand,&decoder));
 ComPtr<IWICBitmapFrameDecode> frame;check(decoder->GetFrame(0,&frame));
 ComPtr<IWICBitmapScaler> scaler;check(wic->CreateBitmapScaler(&scaler));
 UINT w=mini?68:min(960u,UINT(512*scaleUI));
 check(scaler->Initialize(frame.Get(),w,w*3/4,WICBitmapInterpolationModeLinear));
 ComPtr<IWICFormatConverter> convert;check(wic->CreateFormatConverter(&convert));
 check(convert->Initialize(scaler.Get(),GUID_WICPixelFormat32bppPBGRA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom));
 ComPtr<ID2D1Bitmap> result;check(rt->CreateBitmapFromWicBitmap(convert.Get(),&result));
 return result;
}
ID2D1SolidColorBrush* ink(int c,float opacity=1){
 brush->SetColor(ColorF(UINT32(c),opacity));return brush.Get();
}
void box(float x,float y,float w,float h,float r,int c,float opacity=1){
 rt->FillRoundedRectangle(RoundedRect(RectF(x,y,x+w,y+h),r,r),ink(c,opacity));
}
void line(float x,float y,float u,float v,int c,float width=1.6f){
 rt->DrawLine(Point2F(x,y),Point2F(u,v),ink(c),width);
}
void label(const wstring& text,float x,float y,float w,float h,int size,int c,bool bold=false,bool center=false){
 auto& f=styles[size*4+bold*2+center];
 if(!f){
  check(writeFactory->CreateTextFormat(L"Segoe UI",nullptr,bold?DWRITE_FONT_WEIGHT_SEMI_BOLD:DWRITE_FONT_WEIGHT_NORMAL,
   DWRITE_FONT_STYLE_NORMAL,DWRITE_FONT_STRETCH_NORMAL,float(size),L"en-US",&f));
  f->SetTextAlignment(center?DWRITE_TEXT_ALIGNMENT_CENTER:DWRITE_TEXT_ALIGNMENT_LEADING);
  f->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
  f->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
 }
 rt->DrawText(text.c_str(),UINT32(text.size()),f.Get(),RectF(x,y,x+w,y+h),ink(c),D2D1_DRAW_TEXT_OPTIONS_CLIP);
}
void panel(int i,double clock){
 if(loaded[i]!=ids[i]){flags[i]=bitmap(ids[i],false);loaded[i]=ids[i];}
 const float y=68+291.f*i;
 rt->SetTransform(Matrix3x2F::Translation(18,y));
 rt->PushLayer(LayerParameters(RectF(0,0,444,279),mask.Get()),layer.Get());
 auto im=flags[i].Get();auto size=im->GetSize();
 float t=float(clock*1.65+i*3.1);
 rt->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED);
 for(int x=0;x<444;x+=2){
  float u=x/444.f,a=u*10-t,b=u*22-t*1.35f,c=u*5-t*.66f;
  float dy=8*sinf(a)+2*sinf(b)+3*cosf(c);
  float h=307+2*sinf(c),off=(h-279)/2-dy;
  float shade=.205f*cosf(a)+.095f*cosf(b)+.055f*sinf(c)+.034f*cosf(2*a)-.075f;
  auto dst=RectF(float(x),0,float(x+2),279);
  rt->DrawBitmap(im,dst,1,D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,RectF(size.width*u,off*size.height/h,size.width*(x+2)/444,(off+279)*size.height/h));
  rt->FillRectangle(dst,ink(shade>0?white:0x03081b,abs(shade)));
 }
 rt->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
 rt->FillRectangle(RectF(0,0,444,279),tint.Get());
 rt->PopLayer();
 box(19,18,92,29,15,0x0b1120,.68f);
 label(i?tr(L"Получаю",L"You receive"):tr(L"Отдаю",L"You send"),19,18,92,29,13,white,true,true);
 if(edit!=i){
  auto& value=amounts[i];
  int sz=min(49,440/max(1,int(value.size())));
  label(value.empty()?L"0":value,23,162,282,66,sz,white,true);
 }
 label(name(ids[i]),24,232,400,30,15,white);
 box(313,172,110,47,16,0x111726,.68f);
 rt->DrawRoundedRectangle(RoundedRect(RectF(313,172,423,219),16,16),ink(white,.3f));
 label(code(i),319,171,68,47,20,white,true,true);
 line(390,193,395,198,white);line(395,198,400,193,white);
 rt->SetTransform(Matrix3x2F::Identity());
}
void header(){
 box(21,18,32,32,10,mint);
 line(29,31,44,31,navy,2);line(40,27,44,31,navy,2);
 line(30,37,45,37,navy,2);line(30,37,34,41,navy,2);
 label(tr(L"Курс",L"Kurs"),63,0,90,68,21,fg,true);
 box(173,31,7,7,4,online&&!busy?accent:0xe9a544);
 label(busy?tr(L"Проверка…",L"Checking…"):online?tr(L"Онлайн",L"Online"):tr(L"Из памяти",L"Cached"),186,0,80,68,12,dim);
 box(269,18,70,32,12,pill);box(en?304:272,21,32,26,9,light?white:0x364152);
 label(L"RU",272,21,32,26,12,en?dim:accent,true,true);label(L"EN",304,21,32,26,12,en?accent:dim,true,true);
 if(light){box(356,26,16,16,8,fg);box(361,23,14,14,7,bg);}
 else{
  rt->DrawEllipse(Ellipse(Point2F(364,34),4,4),ink(0xffd478),1.6f);
  for(int j=0;j<8;j++){float a=j*.785398f;line(364+7*cosf(a),34+7*sinf(a),364+9*cosf(a),34+9*sinf(a),0xffd478);}
 }
 line(401,34,413,34,fg);line(445,29,455,39,fg);line(445,39,455,29,fg);
}
void footer(){
 label(unit,22,644,385,33,19,fg,true);
 label(source,22,675,380,22,12,dim);
 int width=contactWidth(),left=240-width/2;
 int blue=light?0x00699e:0x74ccff;
 box(float(left),706,float(width),34,17,blue,contactDown?.28f:contactHot?.20f:.11f);
 float x=float(left+23);
 rt->FillEllipse(Ellipse(Point2F(x,723),9,9),ink(0x158dcc));
 line(x-5,723,x+5,719,white,1.5f);
 line(x+5,719,x+3,727,white,1.5f);
 line(x+3,727,x-1,724,white,1.6f);
 line(x-1,724,x+4,720,white,1.6f);
 label(tr(L"Телеграмм разработчика",L"Developer’s Telegram"),float(left+30),705,float(width-40),34,14,blue,true,true);
 rt->SetTransform(Matrix3x2F::Translation(0,-21));
 int sec=clamp(int(ceil((double(deadline)-GetTickCount64())/1000)),0,30);
 rt->DrawEllipse(Ellipse(Point2F(436,692),21,21),ink(accent,.24f),1.5f);
 for(int j=0;j<sec*2;j++){
  float a=j*.104719755f,b=a+.105f;
  line(436+21*sinf(a),692-21*cosf(a),436+21*sinf(b),692-21*cosf(b),accent,1.5f);
 }
 label(to_wstring(sec)+tr(L" с",L" s"),413,669,46,46,13,accent,true,true);
 rt->SetTransform(Matrix3x2F::Identity());
}
void drawList(){
 label(tr(L"Выберите валюту",L"Choose a currency"),28,16,360,48,22,fg,true);
 line(436,35,448,47,fg);line(436,47,448,35,fg);
 box(24,78,432,46,13,pill);
 if(matches.empty())label(tr(L"Валюта не найдена",L"No currencies found"),30,142,400,50,16,dim);
 for(int row=0;row<11&&first+row<int(matches.size());row++){
  int j=matches[first+row];float y=136+row*53.f;
  if(first+row==highlight||j==ids[chooser])box(22,y,426,51,13,first+row==highlight?pill:accent,first+row==highlight?1:.1f);
  auto& b=thumbs[j];if(!b)b=bitmap(j,true);
  rt->DrawBitmap(b.Get(),RectF(34,y+13,68,y+38));
  label(currencies[j].code,83,y,55,51,15,j==ids[chooser]?accent:fg,true);
  label(name(j),139,y,304,51,name(j).size()>33?12:14,dim);
 }
 if(matches.size()>11){
  float h=580.f*11/matches.size();
  box(454,136+(580-h)*first/(matches.size()-11),4,h,2,dim,.7f);
 }
}
void draw(){
 target();rt->BeginDraw();bg=light?white:navy;fg=light?0x152033:white;
 dim=light?0x516074:0xa4aabb;accent=light?0x007659:mint;pill=light?0xedf1f5:0x202632;
 rt->Clear(ColorF(UINT32(bg)));
 if(chooser>=0)drawList();
 else{
  header();
  static double t=0; if(animate||t==0)t=fmod(GetTickCount64()*.001,30000.);
  panel(0,t);panel(1,t);
  box(206,319.5f,68,68,34,bg);box(212,325.5f,56,56,28,mint);
  line(235,363,235,345,navy,2);line(229,351,235,345,navy,2);
  line(245,345,245,363,navy,2);line(245,363,251,357,navy,2);
  footer();
 }
 if(FAILED(rt->EndDraw())){reset();redraw();}
}
#include "window.inc"


