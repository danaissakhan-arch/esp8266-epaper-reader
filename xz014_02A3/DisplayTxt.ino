#include "book.h"
static bool card4=false,source4=true,more4=false,folder4[3];
static String path4="/", notice4;
static unsigned offset4=0;
static uint8_t count4=0, choice4=0;
static void scan4(){
  count4=0;choice4=0;more4=false;displayUpdate=1;notice4="";
  for(int i=0;i<3;i++){txtName[i]="";txtSize[i]=0;folder4[i]=false;}
  Dir dir=card4?SDFS.openDir(path4.c_str()):LittleFS.openDir("");
  unsigned skip=offset4;
  while(dir.next()){
    yield();
    String n=dir.fileName();
    n=n.substring(n.lastIndexOf('/')+1);
    if(!n.length() || n[0]=='.'|| n=="System Volume Information" || n=="__MACOSX")continue;
    bool sub=card4 && dir.isDirectory();
    if(!sub){
      String ext=n.substring(n.lastIndexOf('.')+1); ext.toLowerCase();
      if(ext!="txt" && (!card4 || (ext!="epub"&&ext!="fb2")))continue;
    }
    if(skip){--skip;continue;}
    if(count4==3){more4=true;break;}
    txtName[count4]=card4?path4+n:n;
    folder4[count4]=sub;
    txtSize[count4]=sub?0:dir.fileSize();
    count4++;
  }
  if(!count4)notice4="No books here";
  overtime=millis();
}
static void select4(bool card, bool scan){
  txtFile.close();
  if(sdInitOk){SDFS.end();sdInitOk=false;}
  digitalWrite(SD_CS,HIGH);
  if(card){
    pinMode(15,OUTPUT);digitalWrite(15,HIGH);
    SPI.begin();
    if(!SD.begin(SD_CS,SD_SCK_MHZ(8))){
      SDFS.end();digitalWrite(SD_CS,HIGH);
      notice4="SD unavailable. Check FAT32";
      choice4=1;source4=true;card4=false;displayUpdate=1;return;
    }
    sdInitOk=true;
  }
  source4=false;card4=card;path4="/";offset4=0;if(scan)scan4();
}
void TXT_Init(){
  if(!txtInitState)return;
  txtInitState=false;txtDisplayPage=txtFileDisplay;
  source4=true;choice4=0;displayUpdate=1;notice4="";
  if(direct5<0)return;
  int i=direct5;direct5=-1;
  select4(sd5[i],false);
  if(source4)return;
  source4=true;choice4=0;txtNum=0;
  txtName[0]=name5[i];
  if(!(card4?SDFS.exists(txtName[0]):LittleFS.exists(txtName[0]))){
    notice4="Book missing. Check storage";return;
  }
  txtDisplayPage=txtMainDisplay;PageChange=0;
}
static String crop4(String n){
  int cols=0;
  for(unsigned k=0;k<n.length();++k){
    if((uint8_t(n[k])&192)!=128 && ++cols>28){n.remove(k);n+="..";break;}
  }
  return n;
}
static uint8_t choices4(){return source4?3:count4+(more4?1:0)+(offset4?1:0)+1;}
static String item4(int i){
  if(source4)return i==2?"< Home":i?"Internal memory":"microSD";
  if(i<count4){
    String n=txtName[i].substring(txtName[i].lastIndexOf('/')+1);
    if(!folder4[i]&&n.lastIndexOf('.')>0)n.remove(n.lastIndexOf('.'));
    return crop4((folder4[i]?String("[+] "):String(""))+n);
  }
  i-=count4;
  if(more4 && i--==0)return "Next list >";
  if(offset4 && i--==0)return "< Previous list";
  return path4=="/"?"< Storage":"< Parent folder";
}
void label4(const String &label, int x, int y){
  bool wide=false;
  u8g2Fonts.setFont(u8g2_font_9x15_t_cyrillic);
  for(unsigned i=0; i<label.length();){
    uint8_t a=label[i++];
    int n=a<128?0:a<194?-1:a<224?1:a<240?2:a<245?3:-1;
    uint32_t cp=n<0?'?':n==0?a:(a&(63>>n));
    for(int k=0;k<n;k++){
      if(i>=label.length() || (uint8_t(label[i])&192)!=128){cp='?';break;}
      cp=(cp<<6)|(label[i++]&63);
    }
    if(cp>65535)cp='?';
    if((cp>=0x3000)!=wide){
      wide=!wide;
      u8g2Fonts.setFont(wide?chinese_gb2312:u8g2_font_9x15_t_cyrillic);
    }
    int step=wide?15:9;
    if(x+step>289)break;
    if(cp!=' ')u8g2Fonts.drawGlyph(x,y,cp);
    x+=step;
  }
  u8g2Fonts.setFont(u8g2_font_9x15_t_cyrillic);
}

void display_txtFliaMain(){
  if(idle14())display_bitmap_sleep("* File menu timeout *");
  if(!displayUpdate)return;
  displayUpdate=0;
  display.init(0,0,10,0);
  display.setPartialWindow(0,0,296,128);
  display.firstPage();
  do{
    display.fillScreen(baise);
    u8g2Fonts.setFont(u8g2_font_9x15_t_cyrillic);
    u8g2Fonts.setCursor(4,13);
    if(source4)u8g2Fonts.print("Reader / Storage");
    else if(card4)label4("SD "+path4,4,13);
    else u8g2Fonts.print("Internal memory");
    display.drawLine(3,17,292,17,heise);
    for(uint8_t i=0;i<choices4();++i){
      int top=20+i*18;
      if(i==choice4)display.drawRect(2,top,292,18,heise);
      label4(item4(i),8,top+13);
    }
    if(notice4.length() || source4){
      u8g2Fonts.setCursor(4,120);
      if(notice4.length())u8g2Fonts.print(notice4);
      else u8g2Fonts.print("Tap: move   Hold: select");
    }
    u8g2Fonts.setFont(chinese_gb2312);
  }while(display.nextPage());
  display.powerOff();
}
void key_txtFileMain(){
  pinMode(key_zj,INPUT);
  bool middle=digitalRead(key_zj)==LOW;
  if(!middle && (!rightEnabled||digitalRead(key_yb)!=LOW)){delay(1);return;}
  uint8_t pin=middle?key_zj:key_yb;
  uint32_t t=millis();
  do{if(chord12())return;delay(1);if(!middle && millis()-t>3000){rightEnabled=false;return;}}while(digitalRead(pin)==LOW);
  uint32_t held=millis()-t;
  if(held<20)return;
  delay(25);overtime=millis();displayUpdate=1;
  if(held<500){choice4=(choice4+(middle?1:choices4()-1))%choices4();return;}
  if(source4){
    if(choice4==2){
      if(sdInitOk){txtFile.close();SDFS.end();sdInitOk=false;}
      home5=true;loaded5=false;displayRunModState=1;txtInitState=1;return;
    }
    select4(choice4==0,true);return;
  }
  if(choice4<count4){
    if(folder4[choice4]){path4=txtName[choice4]+"/";offset4=0;scan4();return;}
    String ext=txtName[choice4].substring(txtName[choice4].lastIndexOf('.')+1);ext.toLowerCase();
    if(!txtSize[choice4]||txtSize[choice4]>(ext=="txt"?10485760UL:96UL*1048576)){
      display_partialLine(4,"File too large or empty");delay(1500);return;
    }
    txtNum=choice4;txtDisplayPage=txtMainDisplay;PageChange=0;return;
  }
  int i=choice4-count4;
  if(more4 && i--==0){offset4+=3;scan4();return;}
  if(offset4 && i--==0){offset4-=3;scan4();return;}
  if(path4!="/"){
    path4.remove(path4.length()-1);
    path4.remove(path4.lastIndexOf('/')+1);
    offset4=0;scan4();return;
  }
  if(sdInitOk){SDFS.end();sdInitOk=false;digitalWrite(SD_CS,HIGH);}
  choice4=card4?0:1;source4=true;card4=false;notice4="";
}

// B3: one UTF-8 layout pass for indexing and painting. 32 x 8 fixed cells.
static uint16_t cellsB3[8][32];
static bool ioError4=false;
static uint8_t bufB3[512];
static uint32_t baseB3=0, lenB3=0, posB3=0;
static int byteB3(){
  if(posB3>=txtFile.size()) return -1;
  if(posB3<baseB3 || posB3>=baseB3+lenB3){
    baseB3=posB3;
    if(!txtFile.seek(posB3,SeekSet)){ioError4=true;return -1;}
    lenB3=txtFile.read(bufB3,sizeof(bufB3));
    if(!lenB3 || lenB3>sizeof(bufB3)){ioError4=true;lenB3=0;return -1;}
  }
  return bufB3[posB3++-baseB3];
}
static int runeB3(){
  int a=byteB3();
  if(a<128) return a;
  if(a<194 || a>244) return '?';
  int n=a<224?1:a<240?2:3;
  int cp=a & (63>>n);
  for(int j=0;j<n;++j){
    int b=byteB3();
    if(b<0) return '?';
    if((b&192)!=128){--posB3; return '?';}
    cp=(cp<<6)|(b&63);
  }
  if(cp>65535 || (cp>=0xd800 && cp<=0xdfff) || (n==2 && cp<2048) || n==3)return '?';
  return cp;
}
static bool wideB3(int c){return c>=0x3000;}
static int mapB3(int c){
  if(c==9||c==160||c==0x202f)return ' ';
  if(c==171||c==187||c==0x201c||c==0x201d||c==0x201e)return '"';
  if(c==0x2018||c==0x2019)return 39;
  if(c>=0x2010&&c<=0x2015)return '-';
  if(c==0x2026)return '.';
  if(c>=128 && c<0x400)return '?';
  return c;
}
static bool layoutB3(){
  memset(cellsB3,0,sizeof(cellsB3));
  bool any=false;
  for(int row=0;row<8;){
    int x=0, split=-1;
    uint32_t after=0;
    while(true){
      uint32_t start=posB3;
      int c=runeB3();
      if(c<0)return any;
      if(!(posB3%256))yield();
      if(c==0xfeff||c==0x301||c==0xad||c==13||c==0x200b)continue;
      if(c==10){if(x || (row>0 && cellsB3[row-1][0]))++row;break;}
      if(c<32&&c!=9)continue;
      c=mapB3(c);
      if(c==' '&&!x)continue;
      int w=wideB3(c)?2:1;
      if(x+w>32){
        if(c!=' '){
          if(split>0&&!wideB3(c)){
            posB3=after;
            memset(&cellsB3[row][split],0,(32-split)*sizeof(uint16_t));
          }else posB3=start;
        }
        ++row;break;
      }
      if(c==' '){split=x;after=posB3;}
      cellsB3[row][x]=c; x+=w; any=true;
    }
  }
  return any;
}
static void paintB3(){
  FixedRefresh();
  display.setPartialWindow(0,0,296,128);
  display.firstPage();
  do{
    display.fillScreen(baise);
    for(int y=0;y<8;++y){
      bool wide=false;
      u8g2Fonts.setFont(u8g2_font_9x15_t_cyrillic);
      for(int x=0;x<32;++x){
        uint16_t c=cellsB3[y][x];
        if(!c || c==' ')continue;
        if(wideB3(c)!=wide){
          wide=!wide;
          u8g2Fonts.setFont(wide?chinese_gb2312:u8g2_font_9x15_t_cyrillic);
        }
        u8g2Fonts.drawGlyph(4+x*9,12+y*16,c);
      }
    }
    u8g2Fonts.setFont(chinese_gb2312);
  }while(display.nextPage());
  display.powerOff();
}
String indexB3(String name){
  uint32_t h=2166136261u;
  for(unsigned i=0;i<name.length();i++) h=(h^(uint8_t)name[i])*16777619u;
  return String("/.b3-")+String(h,HEX);
}
static uint32_t getB3(File &f,uint32_t p){
  uint32_t v=0;
  if(!f.seek(p,SeekSet)||f.read((uint8_t*)&v,4)!=4)return 0;
  return v;
}
static bool putB3(File &f,uint32_t v){return f.write((uint8_t*)&v,4)==4;}
static String opened8;
static String pages10;
static const uint32_t stride10=sizeof(cellsB3)+4;
static_assert(sizeof(cellsB3)==512,"Page layout changed");
static uint32_t check10(uint32_t page){
 return ~books6::crc6(~page,(const uint8_t*)cellsB3,sizeof(cellsB3));
}
static bool load10(uint32_t page){
 if(!pages10.length()||!page||page>txt_zys)return false;
 digitalWrite(SD_CS,HIGH);pinMode(MISO,SPECIAL);
 File f=SDFS.open(pages10,"r");uint32_t crc;
 return f && f.size()==txt_zys*stride10 && f.seek((page-1)*stride10,SeekSet)
  && f.read((uint8_t*)cellsB3,sizeof(cellsB3))==sizeof(cellsB3)
  && f.read((uint8_t*)&crc,4)==4 && crc==check10(page);
}
static void paginate10(){
 pages10="";
 if(!card4||!txt_zys||txt_zys>65536)return;
 String name=txtName[txtNum];name.toLowerCase();
 if(!name.endsWith(".epub"))return;
 String target=opened8+".p10";
 if(SDFS.exists(target)){
   pages10=target;
   if(!load10(pageCurrent))pages10="";
   return;
 }
 String tmp=target+"."+String(micros(),HEX);
 if(SDFS.exists(tmp))return;
 File dst=SDFS.open(tmp,"w");
 if(!dst)return;
 books6::status7("Preparing pages...");
 uint32_t count=0,last=millis();
 lenB3=posB3=0;ioError4=false;
 bool good=true;
 while(posB3<txtFile.size()){
   uint32_t start=posB3;
   bool visible=layoutB3();
   if(ioError4||posB3<=start){good=false;break;}
   if(visible){
     uint32_t crc=check10(++count);
     if(count>txt_zys||dst.write((uint8_t*)cellsB3,sizeof(cellsB3))!=sizeof(cellsB3)||!putB3(dst,crc)){good=false;break;}
   }
   if(millis()-last>3500){books6::status7(String("Pages ")+count+" / "+txt_zys);last=millis();}
   yield();
 }
 dst.flush();good=good&&count==txt_zys&&dst.size()==count*stride10&&!dst.getWriteError();dst.close();
 lenB3=posB3=0;ioError4=false;
 if(good && SDFS.rename(tmp.c_str(),target.c_str()))pages10=target;
 else SDFS.remove(tmp.c_str());
}

static bool prepareText10(){

  books6::error6=nullptr;ioError4=false;lenB3=posB3=0;
  txtFile=card4 ? SDFS.open(txtName[txtNum].c_str(),"r") : LittleFS.open(txtName[txtNum],"r");
  if(!txtFile || !txtFile.size())return false;
  if(card4){
    if(!books6::open6(txtName[txtNum],txtFile))return false;
    opened8=books6::actual8;
    uint32_t hash=2166136261u;
    for(int i=0;i<3;i++){
      unsigned n=txtFile.size()>256?256:txtFile.size();
      if(!txtFile.seek((txtFile.size()-n)*i/2,SeekSet) || txtFile.read(bufB3,n)!=n)return false;
      for(unsigned j=0;j<n;j++)hash=(hash^bufB3[j])*16777619u;
    }
    indexesName=indexB3(String("SD:")+txtName[txtNum]+":"+String(hash,HEX));
  }else indexesName=indexB3(txtName[txtNum]);
  if(!txtFile || !txtFile.size())return false;
  File f=LittleFS.open(indexesName,"r");
  if(f && f.size()>=16 && f.size()%4==0 && getB3(f,0)==0x42523301 && getB3(f,4)==txtFile.size()){
    txt_zys=(f.size()-12)/4;
    pageCurrent=read8(indexesName,txt_zys,getB3(f,8));
    if(!pageCurrent||pageCurrent>txt_zys)pageCurrent=1;
    return true;
  }
  f.close();
  books6::status7("Indexing UTF-8...");
  f=LittleFS.open(indexesName,"w");
  if(!f || !putB3(f,0)||!putB3(f,txtFile.size())||!putB3(f,1))return false;
  uint32_t progress=millis();
  txt_zys=0;
  while(posB3<txtFile.size()){
    uint32_t start=posB3;
    bool visible=layoutB3();
    if(millis()-progress>2500){
      books6::status7(String("Indexing ")+String(posB3*100UL/txtFile.size())+"%");
      progress=millis();
    }
    if(ioError4 || posB3<=start)return false;
    if(visible){
      if(!putB3(f,start))return false;
      ++txt_zys;
    }
    yield();
  }
  if(!txt_zys || f.size()!=12+4*txt_zys || !f.seek(0,SeekSet)||!putB3(f,0x42523301))return false;
  f.close(); pageCurrent=1;return true;
}
static bool prepareB3(){
  if(!prepareText10())return false;
  paginate10();
  return true;
}
static uint32_t shown8=0;
static bool warned8=false;
static bool showB3(uint32_t page){
  books6::error6=nullptr;
  if(!page||page>txt_zys)return books6::fail6("Page outside book");
  if(load10(page)){
    pageCurrent=shown8=page;paintB3();overtime=millis();return true;
  }
  File f=LittleFS.open(indexesName,"r");
  uint32_t start;
  if(!f || !f.seek(12+4*(page-1),SeekSet) || f.read((uint8_t*)&start,4)!=4)return books6::fail6("Index read failed");
  f.close();
  if(card4){digitalWrite(SD_CS,HIGH);pinMode(MISO,SPECIAL); }
  for(int attempt=0;attempt<2;attempt++){
    if(attempt){
      if(!card4)break;
      txtFile.close();digitalWrite(SD_CS,HIGH);pinMode(MISO,SPECIAL);
      txtFile=SDFS.open(opened8,"r");lenB3=0;
    }
    ioError4=false;posB3=start;
    if(txtFile && start<txtFile.size() && layoutB3() && !ioError4){
      pageCurrent=shown8=page;
      paintB3();overtime=millis();
      return true;
    }
  }
  return books6::fail6(!txtFile?"SD reopen failed":start>=txtFile.size()?"Bad page offset":ioError4?"SD read failed":"Empty page data");
}
void display_txtRead(){
  shown8=0;warned8=false;pageUpdataCount=6;
  books6::status7("Opening "+txtName[txtNum].substring(txtName[txtNum].lastIndexOf(46)+1));
  if(!prepareB3() || !showB3(pageCurrent)){
    txtFile.close();books6::status7(books6::error6?books6::error6:"SD read or index error",true);
    txtDisplayPage=txtFileDisplay;displayUpdate=1;return;
  }
  if(!touch5(indexesName,txtName[txtNum],card4)){
    display_partialLine(3,"History full");delay(1200);paintB3();
  }
  PageChange=0;
  //**************** 正式看书程序 ****************
  overtime = millis(); //记录时间，超时休眠用
  checkTime12=millis();pending12=false;
  while (txtDisplayPage != txtFileDisplay)
  {
    ESP.wdtFeed();       // 喂狗
    if (low12()) display_bitmap_sleep(String("Low ")+String(bat_vcc,2)+"V");
    else if (idle14()) display_bitmap_sleep("* Reader idle *");

    if (txtDisplayPage == txtMenuMainDisplay)        // 主菜单显示和按键决策txtMenuState
    {
      display_txtMenu();
      key_txtMenu();
    }
    else if (txtDisplayPage == txtMenukeyBoardDisplay)  // 键盘显示和按键决策 keyBoardState
    {
      display_keyBoard();
      key_txtKeyBoard();
    }
    else if ( txtDisplayPage == txtMenuClockDisplay)
      display_txtClockCalibrate();

    else if (txtDisplayPage == txtMainDisplay)  //阅读界面的按键决策，显示界面在loop
      key_txtMode();      // 上下页切换按键决策
    if(PageChange && txtDisplayPage==txtMainDisplay){
      uint32_t next=PageChange==1?pageCurrent+1:(pageCurrent>1?pageCurrent-1:1);
      PageChange=0;
      uint32_t previous=shown8;
      if(!showB3(next)){
        pageCurrent=previous;
        books6::status7(books6::error6,true);
        if(!showB3(previous)){txtDisplayPage=txtFileDisplay;displayUpdate=1;}
      }else if(previous!=next && !save8(indexesName,txt_zys,next) && !warned8){
        warned8=true;books6::status7("Progress not saved",true);paintB3();overtime=millis();
      }
    }
    delay(1);
  }
  txtFile.close();
}

boolean clockInitState = 0;
void display_txtMenu() //主菜单
{
  if (displayUpdate == 0) return;
  displayUpdate = 0;

  float dqy_bfb = ((float)pageCurrent / (float)txt_zys) * 100.0; //当前页，百分比
  String dqy_str = "Read " + String(dqy_bfb) + "%  Page " + String(pageCurrent) + " of " + String(txt_zys) + "";
  const char* dqy_c = dqy_str.c_str();                      // String转换char
  uint16_t zf_width = u8g2Fonts.getUTF8Width(dqy_c);        // 获取字符的长度
  uint16_t dqy_x = (display.width() / 2) - (zf_width / 2);  // 计算字符居中的X坐标（屏幕宽度/2 - 字符宽度/2）

  tmElements_t tm1;
  String newTime1, newTime2;
  if (!card4 && ClockReadCheck())
  {
    Wire.begin(13, 14);
    tm1 = rtc.read(eepUserSet.type_8025T);      // 读取时钟芯片数据
    newTime1 = String(tmYearToCalendar(tm1.Year)) + "/" + String(tm1.Month) + "/" + String(tm1.Day);
    newTime2 = String(tm1.Hour) + ":" + String(tm1.Minute) + ":" + String(tm1.Second);
  }
  else if (clockInitState == 0)
  {
    newTime1 = "Time";
    newTime2 = "N/A";
  }
  else if (clockInitState == 1)
  {
    newTime1 = String(eepUserClock.year) + "/" + String(eepUserClock.month) + "/" + String(eepUserClock.day);
    newTime2 = String(RTC_hour) + ":" + String(RTC_minute) + ":" + String(RTC_seconds);
    //newTime2 = String(RTC_hour) + ":" + String(RTC_minute);
  }

  display.init(0, 0, 10, 0);
  display.setPartialWindow(dqy_x - 5, 0, zf_width + 10, 128);
  display.firstPage();
  do
  {
    //外围圆角框
    display.drawRoundRect(dqy_x - 3, 0, zf_width + 6, 127, 5, 0);
    //电压显示
    float batVCC = bat_vcc;
    uint8_t bat_bfb = batVCC<=BatLow ? 0 : uint8_t(getBatVolBfb(batVCC)+0.5);
    if (bat_bfb > 100) bat_bfb = 100;
    display.drawInvertedBitmap(zf_width + dqy_x - 20, 2, Bitmap_dlsd, 19, 31, heise);
    u8g2Fonts.setCursor(zf_width + dqy_x - 25, 46);
    u8g2Fonts.print(batVCC);
    if (bat_bfb > 99)u8g2Fonts.setCursor(zf_width + dqy_x - 27, 62);
    else if (bat_bfb > 9)u8g2Fonts.setCursor(zf_width + dqy_x - 23, 62);
    else if (bat_bfb > 0)u8g2Fonts.setCursor(zf_width + dqy_x - 18, 62);
    u8g2Fonts.print(String(bat_bfb) + "%");
    //功能项
    u8g2Fonts.setCursor(126, 18 + 21 * 0);
    u8g2Fonts.print("Resume");

    u8g2Fonts.setCursor(130, 18 + 21 * 1);
    u8g2Fonts.print("Sleep");

    u8g2Fonts.setCursor(134, 18 + 21 * 2);
    u8g2Fonts.print("Jump");

    u8g2Fonts.setCursor(100, 18 + 21 * 3);
    if (eepUserSet.fastFlip)u8g2Fonts.print("Fast flip ON");
    else u8g2Fonts.print("Fast flip OFF");

    u8g2Fonts.setCursor(116, 18 + 21 * 4);
    u8g2Fonts.print("Book list");

    u8g2Fonts.setCursor(dqy_x, 18 + 21 * 5); //显示当期阅读进度
    u8g2Fonts.print(dqy_str);

    // 时钟显示
    u8g2Fonts.setCursor(dqy_x, 18 + 21 * 0); //显示当期阅读进度
    u8g2Fonts.print(newTime1);
    u8g2Fonts.setCursor(dqy_x, 18 + 21 * 1); //显示当期阅读进度
    u8g2Fonts.print(newTime2);
    u8g2Fonts.setCursor(dqy_x, 18 + 21 * 2);
    u8g2Fonts.print("Sync");

    if (txtMenuCount == 1)      display.drawRoundRect(122, 18 - 16, 54, 20, 5, 0);
    else if (txtMenuCount == 2) display.drawRoundRect(134 - 3, 39 - 16, 33, 20, 5, 0);
    else if (txtMenuCount == 3) display.drawRoundRect(134 - 3, 60 - 16, 33, 20, 5, 0);
    else if (txtMenuCount == 4) display.drawRoundRect(100 - 3, 81 - 16, 102, 20, 5, 0);
    else if (txtMenuCount == 5) display.drawRoundRect(108 - 3, 102 - 16, 89, 20, 5, 0);

    else if (txtMenuCount == 6) display.drawRoundRect(dqy_x - 2, 60 - 16, 32, 20, 5, 0);
  }
  while (display.nextPage());
  display.powerOff();
}

void display_keyBoard() //TXT阅读器菜单的数字键盘
{
  if (displayUpdate == 0) return;
  displayUpdate = 0;
  //u8g2Fonts.setFontMode(1);
  display.init(0, 0, 10, 0);
  display.setPartialWindow(76, 16, 153, 48);
  display.firstPage();
  do
  {
    uint8_t num_x = 80;
    uint8_t num_y = 42;
    uint8_t num_x1 = 10;
    display.drawRoundRect(77, 17, 152, 47, 5, 0); //圆角外框

    u8g2Fonts.setCursor(num_x, num_y);
    u8g2Fonts.print("0 1 2 3 4 5 6 7 8 9 < OK X");

    u8g2Fonts.setCursor(134, 60);
    u8g2Fonts.print("Jump");

    u8g2Fonts.setCursor(168, 60);
    u8g2Fonts.print(keyBoardNum);

    if (keyBoardCount == 0)       u8g2Fonts.setCursor(num_x - 1, num_y - 12);       //0
    else if (keyBoardCount == 1)  u8g2Fonts.setCursor(num_x + num_x1 * 1 - 1, num_y - 12); //1
    else if (keyBoardCount == 2)  u8g2Fonts.setCursor(num_x + num_x1 * 2, num_y - 12); //2
    else if (keyBoardCount == 3)  u8g2Fonts.setCursor(num_x + num_x1 * 3 + 2, num_y - 12); //3
    else if (keyBoardCount == 4)  u8g2Fonts.setCursor(num_x + num_x1 * 4 + 3, num_y - 12); //4
    else if (keyBoardCount == 5)  u8g2Fonts.setCursor(num_x + num_x1 * 5 + 3, num_y - 12); //5
    else if (keyBoardCount == 6)  u8g2Fonts.setCursor(num_x + num_x1 * 6 + 5, num_y - 12); //6
    else if (keyBoardCount == 7)  u8g2Fonts.setCursor(num_x + num_x1 * 7 + 6, num_y - 12); //7
    else if (keyBoardCount == 8)  u8g2Fonts.setCursor(num_x + num_x1 * 8 + 7, num_y - 12); //8
    else if (keyBoardCount == 9)  u8g2Fonts.setCursor(num_x + num_x1 * 9 + 8, num_y - 12); //9
    else if (keyBoardCount == 10) u8g2Fonts.setCursor(num_x + num_x1 * 10 + 9, num_y - 12); //<
    else if (keyBoardCount == 11) u8g2Fonts.setCursor(num_x + num_x1 * 11 + 14, num_y - 12); //OK
    else if (keyBoardCount == 12) u8g2Fonts.setCursor(num_x + num_x1 * 13 + 10, num_y - 12); //X
    u8g2Fonts.print("*");
  }
  while (display.nextPage());
  //display.powerOff();
}

void zhidingDisplay(uint16_t x , uint16_t y, String t) //指定刷新位置
{
  display.setPartialWindow(76, 16, 153, 48);
  display.firstPage();
  do
  {
    display.drawRoundRect(77, 17, 152, 47, 5, 0); //圆角外框
    u8g2Fonts.setCursor(x, y);
    u8g2Fonts.print(t);
  }
  while (display.nextPage());
  display.powerOff(); //关闭屏幕电源
}
void txtClockCalibrateOff() //时钟停止
{
  displayUpdate = 1;//允许更新屏幕
  txtDisplayPage = txtMenuMainDisplay; //切换至主菜单
  timeClient.end();
  WifiShutdown(); //正真的关闭WIFI
}
void display_txtClockCalibrate() //时钟校准
{
  if (displayUpdate == 0) return;
  displayUpdate = 0;
  display.init(0, 0, 10, 0);
  //display.setPartialWindow(76, 16, 153, 48);

  connectToWifi();
  uint8_t wifi_count = 0;
  while (!WiFi.isConnected()) //wifiMulti.run() != WL_CONNECTED
  {
    zhidingDisplay(80, 48, "Connect " + WiFi.SSID() + " " + String(wifi_count));
    //Serial.println("Connecting...");
    delay(1000);
    wifi_count++;
    if (wifi_count > 15)
    {
      zhidingDisplay(80, 48, "Connect " + WiFi.SSID() + " failed");
      delay(1000);
      return txtClockCalibrateOff();
    }
  }

  zhidingDisplay(80, 48, "Getting date");
  if (ParseRiQi(callHttps("https://api.xygeng.cn/day"), &riqi))
  {
    RTC_clock_code = 200; // 错误代码
    ESP.rtcUserMemoryWrite(RTCdz_clock_code, &RTC_clock_code, sizeof(RTC_clock_code));
    strcpy(eepUserClock.year, riqi.year);         // 年
    strcpy(eepUserClock.month, riqi.month);       // 月
    strcpy(eepUserClock.day, riqi.date);          // 日
    strcpy(eepUserClock.week, riqi.day);          // 星期几
    strcpy(eepUserClock.festival, riqi.festival); // 节日名
    EEPROM.put(eeprom_address1, eepUserClock);
    EEPROM.commit(); //保存
    EEPROM.get(eeprom_address1, eepUserClock);
    zhidingDisplay(80, 48, "Date synced");
  }
  else {
    zhidingDisplay(80, 48, "Date sync failed " + String(riqi.code));
    delay(600);
    return txtClockCalibrateOff();
  }

  uint8_t update_count = 0;
  timeClient.begin();
  while (timeClient.update() == 0 && update_count < 10)
  {
    zhidingDisplay(80, 48, "Syncing time");
    //Serial.println("Syncing time");
    update_count++;
    delay(900);
    if (update_count == 3)      timeClient.setPoolServerName("s2k.time.edu.cn");
    else if (update_count == 5) timeClient.setPoolServerName("1d.time.edu.cn");
    else if (update_count == 7) timeClient.setPoolServerName("s1c.time.edu.cn");
    else if (update_count == 9) timeClient.setPoolServerName("ntp.sjtu.edu.cn");
  }
  if (update_count >= 13)
  {
    zhidingDisplay(80, 48, "Time sync failed");
    delay(600);
    return txtClockCalibrateOff();
  }
  else
  {
    zhidingDisplay(80, 48, "Time synced");

    RTC_hour = timeClient.getHours();
    RTC_minute = timeClient.getMinutes();
    RTC_seconds = timeClient.getSeconds();

    ESP.rtcUserMemoryWrite(RTCdz_minute, &RTC_minute, sizeof(RTC_minute));
    ESP.rtcUserMemoryWrite(RTCdz_hour, &RTC_hour, sizeof(RTC_hour));
    ESP.rtcUserMemoryWrite(RTCdz_seconds, &RTC_seconds, sizeof(RTC_seconds));

    //将时间数据写入BL8025T时钟芯片并检查数据完整性
    tmElements_t tm;
    tm.Year = CalendarYrToTm(atoi(eepUserClock.year));
    tm.Month = atoi(eepUserClock.month);
    tm.Day = atoi(eepUserClock.day);
    tm.Hour = RTC_hour;
    tm.Minute = RTC_minute;
    tm.Second = RTC_seconds;
    if (tmYearToCalendar(tm.Year) < 2020 || tmYearToCalendar(tm.Year) > 2099) RTC_8025T_error = 1;
    else if (tm.Month <= 0 || tm.Month > 12) RTC_8025T_error = 2;
    else if (tm.Day <= 0 || tm.Day > 31) RTC_8025T_error = 3;
    else if (tm.Hour < 0 || tm.Hour > 24) RTC_8025T_error = 4;
    else if (tm.Minute < 0 || tm.Minute > 60) RTC_8025T_error = 5;
    else if (tm.Second < 0 || tm.Second > 60) RTC_8025T_error = 6;
    else RTC_8025T_error = 0;
    if (RTC_8025T_error == 0)
    {
      Wire.begin(13, 14); // 初始化I2C引脚
      rtc.write(tm);      // 写入时钟芯片数据
    }
    else {
      zhidingDisplay(80, 48, "时钟数据出错：" + String(RTC_8025T_error));
      delay(600);
      return txtClockCalibrateOff();
    }

    //检查BL8025T时钟芯片读取数据是否有错
    Wire.begin(13, 14); // 初始化I2C引脚
    tm = rtc.read(eepUserSet.type_8025T);    // 读取时钟芯片数据
    display.init(0, 0, 10, 0);
    if (tmYearToCalendar(tm.Year) < 2020 || tmYearToCalendar(tm.Year) > 2099) RTC_8025T_error = 1;
    else if (tm.Month <= 0 || tm.Month > 12) RTC_8025T_error = 2;
    else if (tm.Day <= 0 || tm.Day > 31) RTC_8025T_error = 3;
    else if (tm.Hour < 0 || tm.Hour > 24) RTC_8025T_error = 4;
    else if (tm.Minute < 0 || tm.Minute > 60) RTC_8025T_error = 5;
    else if (tm.Second < 0 || tm.Second > 60) RTC_8025T_error = 6;
    else RTC_8025T_error = 0;
    if (RTC_8025T_error == 0)
    {
      zhidingDisplay(80, 48, "Clock updated");
      delay(600);
      return txtClockCalibrateOff();
    }
    else
    {
      //txtClock.attach(59.7, tickerTxtClock); //启动软件定时器
      if (ITimer.attachInterruptInterval(1000 * 1000, tickerTxtClock)) //1秒 硬件定时器
      {
        clockInitState = 1; //标记初始化成功
        zhidingDisplay(80, 48, "定时器启动成功");
      }
      else zhidingDisplay(80, 48, "定时器启动失败");
      delay(600);
      txtClockCalibrateOff();
      return;
    }
  }
}

