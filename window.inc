wstring lower(wstring s){
 if(!s.empty())CharLowerBuff(s.data(),DWORD(s.size()));
 replace(s.begin(),s.end(),L'ё',L'е');return s;
}
wstring input(){
 wchar_t s[128]{};GetWindowText(field,s,128);return s;
}
void filter(){
 auto q=lower(input());matches.clear();
 for(int i=0;i<int(size(currencies));i++)
  if(lower(wstring(currencies[i].code)+L" "+name(i)).find(q)!=wstring::npos)matches.push_back(i);
 first=highlight=0;redraw();
}
bool focused=false;
void cadence(){
 KillTimer(wnd,3);
 if(!IsIconic(wnd)&&chooser<0){
  BOOL motion=TRUE;SystemParametersInfo(SPI_GETCLIENTAREAANIMATION,0,&motion,0);
  animate=motion&&focused; SetTimer(wnd,3,animate?50:1000,nullptr);
 }
}
void endInput(){
 edit=chooser=-1;
 ShowWindow(field,SW_HIDE);SetFocus(wnd);
 thumbs.clear();cadence();redraw();
}
void pick(int row){
 if(row<0||row>=int(matches.size()))return;
 int j=matches[row];
 if(ids[1-chooser]==j)swap(ids[0],ids[1]);else ids[chooser]=j;
 compute();endInput();
}
void setFont(int px){
 auto old=font;
 font=CreateFont(-int(px*scaleUI),0,0,0,px>18?600:400,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
 SendMessage(field,WM_SETFONT,(WPARAM)font,TRUE);
 if(old)DeleteObject(old);
}
void openInput(int i,bool search){
 changing=true;
 chooser=search?i:-1;edit=search?-1:i;
 wstring value;
 if(!search){
  if(i!=active){
   raw=amounts[i];active=i;
   erase(raw,L' ');if(en)erase(raw,L',');else replace(raw.begin(),raw.end(),L',',L'.');
   compute();
  }
  value=raw;if(!en)replace(value.begin(),value.end(),L'.',L',');
 }
 setFont(search?17:36);
 SendMessage(field,EM_SETLIMITTEXT,search?80:30,0);
 SetWindowText(field,value.c_str());
 SendMessage(field,EM_SETCUEBANNER,TRUE,(LPARAM)(search?tr(L"Поиск по названию или коду",L"Search by name or code"):L"0"));
 SetWindowPos(field,HWND_TOP,int((search?36:40)*scaleUI),int((search?90:242+i*291)*scaleUI),
  int((search?399:278)*scaleUI),int((search?25:47)*scaleUI),SWP_SHOWWINDOW);
 SetFocus(field);SendMessage(field,EM_SETSEL,0,-1);
 changing=false;if(search)filter();cadence();redraw();
}
LRESULT CALLBACK editProc(HWND h,UINT m,WPARAM a,LPARAM b){
 if(m==WM_KEYDOWN){
  if(a==VK_ESCAPE||a==VK_RETURN){
   if(chooser>=0&&a==VK_RETURN)pick(highlight);else endInput();
   return 0;
  }
  if(a==VK_TAB&&edit>=0){openInput(1-edit,false);return 0;}
  if(chooser>=0&&(a==VK_DOWN||a==VK_UP)&&!matches.empty()){
   highlight=clamp(highlight+(a==VK_DOWN?1:-1),0,int(matches.size())-1);
   first=clamp(first,highlight-10,highlight);redraw();return 0;
  }
 }
 if(m==WM_CHAR&&(a==13||a==9||a==27))return 0;
 if(m==WM_MOUSEWHEEL)return SendMessage(wnd,m,a,b);
 return CallWindowProc(previousEdit,h,m,a,b);
}
void changed(){
 if(changing)return;
 if(chooser>=0){filter();return;}
 if(edit<0)return;
 auto text=input();wstring clean;
 bool decimal=false;int digits=0;
 for(auto c:text){
  if(c>='0'&&c<='9'&&digits<(decimal?12:15)){clean+=c;digits++;}
  else if((c=='.'||c==',')&&!decimal){
   if(en&&c==','&&text.find('.')!=wstring::npos)continue;
   clean+=en?L'.':L',';decimal=true;digits=0;
  }
 }
 if(text!=clean){
  changing=true;SetWindowText(field,clean.c_str());SendMessage(field,EM_SETSEL,-1,-1);changing=false;
 }
 raw=clean;replace(raw.begin(),raw.end(),L',',L'.');compute();redraw();
}
void click(int x,int y){
 if(chooser>=0){
  if(y<70&&x>402)endInput(); else if(x>=447&&y>=136&&y<719){first=int((y-136)/582.f*max(0,int(matches.size())-11));highlight=first;redraw();}
  else if(y>=136&&y<719)pick(first+(y-136)/53);
  return;
 }
 if(edit>=0)endInput();
 if(y<68){
  if(x>429){PostMessage(wnd,WM_CLOSE,0,0);return;}
  if(x>385){ShowWindow(wnd,SW_MINIMIZE);return;}
  if(x>342){light=!light;ofstream(dir/L"appearance.txt")<<(light?2:0);theme();return;}
  if(x>=267){en=x>=304;theme();return;}
  ReleaseCapture();SendMessage(wnd,WM_NCLBUTTONDOWN,HTCAPTION,0);return;
 }
 if((x-240)*(x-240)+(y-354)*(y-354)<1024){swap(ids[0],ids[1]);compute();redraw();return;}
 int i=y>=359;
 int dy=y-68-i*291;
 if(dy>=0&&dy<279&&x>18&&x<462)openInput(i,x>=327);
}
LRESULT CALLBACK proc(HWND w,UINT m,WPARAM a,LPARAM b){
 switch(m){
 case WM_NCCALCSIZE:return 0;
 case WM_ERASEBKGND:return 1;
 case WM_ACTIVATE: focused=LOWORD(a)!=WA_INACTIVE; if(wnd){cadence();redraw();} break;
 case WM_SIZE: if(a==SIZE_MINIMIZED){KillTimer(w,3); reset(); return 0;} [[fallthrough]]; case WM_SETTINGCHANGE:
  if(wnd){cadence();redraw();}
  break;
 case WM_PAINT:{
  PAINTSTRUCT ps;BeginPaint(w,&ps);
  try{if(wnd&&!IsIconic(w))draw();}catch(HRESULT){reset();}
  EndPaint(w,&ps);return 0;
 }
 case WM_CTLCOLOREDIT:{
  auto dc=(HDC)a;COLORREF bgc=chooser>=0?(light?RGB(237,241,245):RGB(32,38,50)):RGB(20,27,42);
  SetBkColor(dc,bgc);SetTextColor(dc,chooser>=0&&light?RGB(21,32,51):RGB(255,255,255));
  SetDCBrushColor(dc,bgc);return (LRESULT)GetStockObject(DC_BRUSH);
 }
 case WM_COMMAND:if(HIWORD(a)==EN_CHANGE)changed();return 0;
 case WM_MOUSEMOVE:{
  bool over=onContact(int(GET_X_LPARAM(b)/scaleUI),int(GET_Y_LPARAM(b)/scaleUI));
  if(over!=contactHot){
   contactHot=over;redraw();
   if(over){TRACKMOUSEEVENT track{sizeof(track),TME_LEAVE,w,0};TrackMouseEvent(&track);}
  }
  if(over)SetCursor(LoadCursor(nullptr,IDC_HAND));
  return 0;
 }
 case WM_MOUSELEAVE:contactHot=false;redraw();return 0;
 case WM_CAPTURECHANGED:contactDown=false;redraw();return 0;
 case WM_LBUTTONDOWN:{
  int x=int(GET_X_LPARAM(b)/scaleUI),y=int(GET_Y_LPARAM(b)/scaleUI);
  if(onContact(x,y)){
   if(edit>=0)endInput();
   contactDown=true;SetCapture(w);redraw();
  }else click(x,y);
  return 0;
 }
 case WM_LBUTTONUP:
  if(contactDown){
   contactDown=false;ReleaseCapture();redraw();
   if(onContact(int(GET_X_LPARAM(b)/scaleUI),int(GET_Y_LPARAM(b)/scaleUI))&&developerUrl[0]){
    if((INT_PTR)ShellExecuteW(w,L"open",developerUrl,nullptr,nullptr,SW_SHOWNORMAL)<=32)
     MessageBoxW(w,developerUrl,tr(L"Откройте ссылку в браузере",L"Open this link in your browser"),MB_ICONINFORMATION);
   }
  }
  return 0;
 case WM_MOUSEWHEEL:
  if(chooser>=0){
   first=clamp(first-GET_WHEEL_DELTA_WPARAM(a)/40,0,max(0,int(matches.size())-11));
   highlight=first;redraw();
  }return 0;
 case WM_KEYDOWN:if(a==VK_TAB)openInput(active,false);return 0;
 case WM_TIMER:
  if(a==1)refresh();
  if(a==3&&!IsIconic(w)&&chooser<0){
   if(rt&&(rt->CheckWindowState()&D2D1_WINDOW_STATE_OCCLUDED))break;
   redraw();
  }
  return 0;
 case done:{
  unique_ptr<Result> result((Result*)b);busy=false;
  backupOK=!result->backup.empty()&&accept(wide(result->backup));
  primaryOK=merge(result->primary);
  if(backupOK)ofstream(dir/L"cache.json",ios::binary)<<result->backup;
  if(primaryOK)ofstream(dir/L"awesome.json",ios::binary)<<result->primary;
  compute();redraw();return 0;
 }
 case WM_DESTROY:PostQuitMessage(0);return 0;
 }
 return DefWindowProc(w,m,a,b);
}
int WINAPI wWinMain(HINSTANCE hi,HINSTANCE,LPWSTR,int){
 SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
 winrt::init_apartment(winrt::apartment_type::single_threaded);
 dir=fs::path(_wgetenv(L"LOCALAPPDATA"))/L"KursDesktop";
 fs::create_directories(dir);
 int mode=0;
 if(!(ifstream(dir/L"appearance.txt")>>mode)||mode<0||mode>3)mode=0;
 mode=startupMode(mode,GetUserDefaultUILanguage());light=mode&2;en=mode&1;
 accept(resource(103));
 ifstream f(dir/L"cache.json",ios::binary);
 if(f)accept(wide(string(istreambuf_iterator<char>(f),{})));
 ifstream old(dir/L"awesome.json",ios::binary);
 if(old)merge(string(istreambuf_iterator<char>(old),{}));
 check(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,factory.GetAddressOf()));
 check(factory->CreateRoundedRectangleGeometry(RoundedRect(RectF(0,0,444,279),24,24),&mask));
 check(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,__uuidof(IDWriteFactory),(IUnknown**)writeFactory.GetAddressOf()));
 check(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&wic)));
 WNDCLASS wc{};wc.lpfnWndProc=proc;wc.hInstance=hi;wc.lpszClassName=L"KursDesktop";
 wc.hIcon=LoadIcon(hi,MAKEINTRESOURCE(1));wc.hCursor=LoadCursor(nullptr,IDC_ARROW);RegisterClass(&wc);
 RECT r;SystemParametersInfo(SPI_GETWORKAREA,0,&r,0);
 scaleUI=min({GetDpiForSystem()/96.f,(r.bottom-r.top-16)/750.f,(r.right-r.left-16)/480.f});
 int width=int(480*scaleUI),height=int(750*scaleUI);
 wnd=CreateWindow(wc.lpszClassName,L"Kurs",WS_POPUP|WS_MINIMIZEBOX|WS_SYSMENU|WS_CAPTION|WS_CLIPCHILDREN,(r.right+r.left-width)/2,(r.bottom+r.top-height)/2,width,height,nullptr,nullptr,hi,nullptr);
 field=CreateWindow(L"EDIT",L"",WS_CHILD|ES_AUTOHSCROLL,0,0,0,0,wnd,(HMENU)10,hi,nullptr);
 previousEdit=(WNDPROC)SetWindowLongPtr(field,GWLP_WNDPROC,(LONG_PTR)editProc);
 int corner=2;DwmSetWindowAttribute(wnd,33,&corner,sizeof(corner));
 theme();ShowWindow(wnd,SW_SHOW);focused=GetForegroundWindow()==wnd;cadence();refresh();
 MSG msg;while(GetMessage(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessage(&msg);}
 if(font)DeleteObject(font);reset();return 0;
}


