#pragma once
#define NOMINMAX
#define UNICODE
#include <windows.h>
#include <winhttp.h>
#include <dwmapi.h>
#include <shlwapi.h>
#include <wrl.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Data.Json.h>
#include <d2d1.h>
#include <dwrite.h>
#include <wincodec.h>
#include <windowsx.h>
#include <commctrl.h>
#include <vector>
#include <iomanip>
#include <cmath>
#include <algorithm>
#include <fstream>
#include <thread>
#include <filesystem>
#include <sstream>
#include <map>
#include <ctime>
#include <future>
using namespace Microsoft::WRL;
using namespace winrt::Windows::Data::Json;
using namespace std;
namespace fs=std::filesystem;
HWND wnd;
ULONGLONG deadline=0;
fs::path dir;
map<wstring,double> rates;

double stamp=0;
bool busy=false,preview=false;
constexpr UINT done=WM_APP+1;
wstring wide(const string& s){return winrt::to_hstring(s).c_str();}
wstring resource(int id){
 auto r=FindResource(nullptr,MAKEINTRESOURCE(id),RT_RCDATA);
 return wide(string((char*)LockResource(LoadResource(nullptr,r)),SizeofResource(nullptr,r)));
}
bool accept(const wstring& s){
 try{
  auto doc=JsonObject::Parse(s);
  auto t=doc.GetNamedNumber(L"timestamp");
  if(t<stamp||doc.GetNamedString(L"base")!=L"USD")return false;
  map<wstring,double> temp;
  for(auto p:doc.GetNamedObject(L"rates")){
   double v=p.Value().GetNumber();
   if(v>0&&v<1e12)temp[p.Key().c_str()]=v;
  }
  if(temp[L"USD"]!=1||!temp[L"RUB"])return false;
  for(auto& p:rates)if(!temp.count(p.first))return false;
  rates.swap(temp); stamp=t;return true;
 }catch(...){return false;}
}
struct Http{
 HINTERNET h;
 ~Http(){if(h)WinHttpCloseHandle(h);}
 operator HINTERNET(){return h;}
};
struct Quote{double value; long long time;};
map<wstring,Quote> live;
bool primaryOK=false,backupOK=false;
bool merge(const string& body){
 try{
  auto quotes=JsonObject::Parse(wide(body));
  bool valid=false;
  for(auto item:quotes){
   try{
    auto q=item.Value().GetObject();
    wstring c=q.GetNamedString(L"codein").c_str();
    if(q.GetNamedString(L"code")!=L"USD"||!rates.count(c)||c==L"USD")continue;
    double bid=stod(q.GetNamedString(L"bid").c_str()),ask=stod(q.GetNamedString(L"ask").c_str());
    long long t=stoll(q.GetNamedString(L"timestamp").c_str());
    if(!(bid>0&&ask>=bid&&ask<1e12)||t<=0||t>time(nullptr)+120)continue;
    if(t>=live[c].time)live[c]={(bid+ask)/2,t};
    valid=true;
   }catch(...){}
  }
  return valid;
 }catch(...){return false;}
}
string download(bool primary){
 Http session{WinHttpOpen(L"Kurs/1.0",WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,nullptr,nullptr,0)};
 if(!session.h)return {};
 WinHttpSetTimeouts(session,4000,5000,5000,7000);
 Http host{WinHttpConnect(session,primary?L"economia.awesomeapi.com.br":L"api.exchangerate.fun",443,0)};
 if(!host.h)return {};
 Http req{WinHttpOpenRequest(host,L"GET",primary?L"/json/last/USD-AED,USD-AFN,USD-ALL,USD-AMD,USD-AOA,USD-ARS,USD-AUD,USD-AZN,USD-BBD,USD-BDT,USD-BGN,USD-BHD,USD-BIF,USD-BND,USD-BOB,USD-BRL,USD-BSD,USD-BWP,USD-BYN,USD-BZD,USD-CAD,USD-CHF,USD-CLP,USD-CNH,USD-CNY,USD-COP,USD-CRC,USD-CUP,USD-CZK,USD-DJF,USD-DKK,USD-DOP,USD-DZD,USD-EGP,USD-ETB,USD-EUR,USD-FJD,USD-GBP,USD-GEL,USD-GHS,USD-GMD,USD-GNF,USD-GTQ,USD-HKD,USD-HNL,USD-HTG,USD-HUF,USD-IDR,USD-ILS,USD-INR,USD-IQD,USD-IRR,USD-ISK,USD-JMD,USD-JOD,USD-JPY,USD-KES,USD-KGS,USD-KHR,USD-KMF,USD-KRW,USD-KWD,USD-KYD,USD-KZT,USD-LAK,USD-LBP,USD-LKR,USD-LSL,USD-LYD,USD-MAD,USD-MDL,USD-MGA,USD-MKD,USD-MMK,USD-MNT,USD-MOP,USD-MUR,USD-MVR,USD-MWK,USD-MXN,USD-MYR,USD-MZN,USD-NAD,USD-NGN,USD-NIO,USD-NOK,USD-NPR,USD-NZD,USD-OMR,USD-PAB,USD-PEN,USD-PGK,USD-PHP,USD-PKR,USD-PLN,USD-PYG,USD-QAR,USD-RON,USD-RSD,USD-RUB,USD-RWF,USD-SAR,USD-SCR,USD-SDG,USD-SEK,USD-SGD,USD-SOS,USD-SVC,USD-SYP,USD-SZL,USD-THB,USD-TJS,USD-TMT,USD-TND,USD-TRY,USD-TTD,USD-TWD,USD-TZS,USD-UAH,USD-UGX,USD-UYU,USD-UZS,USD-VND,USD-VUV,USD-XAF,USD-XCD,USD-XOF,USD-XPF,USD-YER,USD-ZAR":L"/latest?base=USD",nullptr,nullptr,nullptr,WINHTTP_FLAG_SECURE|WINHTTP_FLAG_REFRESH)};
 if(primary&&req.h){
  DWORD noRedirect=WINHTTP_DISABLE_REDIRECTS;
  if(!WinHttpSetOption(req,WINHTTP_OPTION_DISABLE_FEATURE,&noRedirect,sizeof(noRedirect)))return {};
  if(auto key=_wgetenv(L"KURS_AWESOME_API_KEY");key&&*key&&!wcspbrk(key,L"\r\n")){
   wstring header=wstring(L"x-api-key: ")+key;
   WinHttpAddRequestHeaders(req,header.c_str(),-1,WINHTTP_ADDREQ_FLAG_ADD);
  }
 }
 if(!req.h||!WinHttpSendRequest(req,nullptr,0,nullptr,0,0,0)||!WinHttpReceiveResponse(req,nullptr))return {};
 DWORD code=0,size=sizeof(code);
 if(!WinHttpQueryHeaders(req,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&code,&size,nullptr)||code!=200)return {};
 string s;
 char block[4096];DWORD n;
 while(s.size()<65536&&WinHttpReadData(req,block,sizeof(block),&n)){
  if(!n)return s;
  s.append(block,n);
 }
 return {};
}
struct Result{string primary,backup;};
void refresh(){
 if(busy)return;
 busy=true;deadline=GetTickCount64()+30000;
 SetTimer(wnd,1,30000,nullptr);
 thread([]{
  auto backup=async(launch::async,download,false);
  auto result=new Result{download(true),backup.get()};
  if(!PostMessage(wnd,done,0,(LPARAM)result))delete result;
 }).detach();
}
constexpr int startupMode(int saved, LANGID language){
 return (saved & 2) | (PRIMARYLANGID(language)==LANG_RUSSIAN ? 0 : 1);
}
static_assert(startupMode(1,0x0419)==0 && startupMode(3,0x0419)==2);
static_assert(startupMode(0,0x0409)==1 && startupMode(2,0x0407)==3);

