#pragma once
#include <new>
#define UZLIB_CONF_PARANOID_CHECKS 1
namespace books6 {
static String actual8;
static void status7(const String &msg,bool error=false){
 display.init(0,0,10,0);
 display.setPartialWindow(0,0,296,128);
 display.firstPage();
 do{
  display.fillScreen(baise);
  u8g2Fonts.setFont(u8g2_font_9x15_t_cyrillic);
  label4(error?"B14 / Reader notice":"B14 / Reader",6,19);
  display.drawLine(4,25,291,25,heise);
  label4(msg,6,61);
  label4(error?"Press middle to return":"Please wait...",6,108);
  u8g2Fonts.setFont(chinese_gb2312);
 }while(display.nextPage());
 display.powerOff();
 if(error){
  pinMode(key_zj,INPUT);
  while(digitalRead(key_zj)!=LOW)delay(10);
  while(digitalRead(key_zj)==LOW)delay(10);
  delay(35);overtime=millis();
 }
}
#include "uzlib.h"
static const uint32_t MB6=1048576;
static const char *error6=nullptr;
static bool fail6(const char *s){if(!error6)error6=s;return false;}
static uint32_t hash6(const String &s){
  uint32_t h=2166136261u;
  for(unsigned i=0;i<s.length();i++)h=(h^uint8_t(s[i]))*16777619u;
  return h;
}
static uint32_t crc6(uint32_t c,const uint8_t *p,unsigned n){
  while(n--){
    c^=*p++;
    for(int k=0;k<8;k++)c=(c>>1)^((0-(c&1))&0xedb88320u);
  }return c;
}
struct Reader6{
  File f; uint8_t b[512]; unsigned at=0,n=0;bool bad=false;
  bool begin(const String &s){f.close();at=n=0;bad=false;f=SDFS.open(s,"r");return bool(f);}
  int get(){
    if(at==n){
      if(!f || !f.available())return -1;
      yield();n=f.read(b,sizeof b);at=0;
      if(!n||n>sizeof b){at=n=0;bad=true;return -1;}
    }
    return b[at++];
  }
  bool seek(uint32_t p){at=n=0;return f.seek(p,SeekSet);}
  bool read(void* dst,unsigned size){
    uint8_t *q=(uint8_t*)dst;
    while(size--){int x=get();if(x<0)return false;*q++=x;}
    return true;
  }
};
struct Writer6{
  File f;uint8_t b[512];unsigned n=0;uint32_t total=0;
  bool begin(const String &s){n=total=0;f=SDFS.open(s,"w");return bool(f);}
  bool flush(){if(n && f.write(b,n)!=n)return fail6("SD write failed");n=0;yield();return true;}
  bool put(uint8_t c){
    if(total>=10*MB6)return fail6("Text exceeds 10 MB");
    b[n++]=c;total++;return n<sizeof b || flush();
  }
  bool finish(){if(!flush())return false;f.flush();bool ok=f.size()==total && !f.getWriteError();f.close();return ok;}
};
struct Unpack6{
  uzlib_uncomp z;
  uint8_t packed[512],part[2048],older[4][512];
  File src, dst;
  uint32_t remain, written, olderBase[4];
};
static Unpack6 *un6;
static int input6(uzlib_uncomp *d){
  Unpack6 &u=*un6;
  unsigned n=u.remain<512?u.remain:512;
  if(!n||u.src.read(u.packed,n)!=n)return -1;
  u.remain-=n;d->source=u.packed+1;d->source_limit=u.packed+n;
  yield();return u.packed[0];
}
static int back6(uint32_t pos){
  Unpack6 &u=*un6;
  if(pos>=u.written)return pos-u.written<sizeof u.part?u.part[pos-u.written]:-1;
  uint32_t base=pos&~511u;
  unsigned slot=(base>>9)&3; if(base!=u.olderBase[slot]){
    if(!u.dst.seek(base,SeekSet)||u.dst.read(u.older[slot],512)!=512)return -1;
    u.olderBase[slot]=base;yield();
  }
  return u.older[slot][pos-base];
}
#include "inflate.inc"
#undef destSize
#undef destStart
#undef readSource
#undef TINF_PUT
static uint16_t le16(const uint8_t *b){return b[0]|(uint16_t(b[1])<<8);}
static uint32_t le32(const uint8_t *b){return le16(b)|(uint32_t(le16(b+2))<<16);}
struct Member6 {uint32_t hash,offset,packed,size,crc,method;};
struct Ref6 {uint32_t id,path;};
struct Book6{
  File zip;
  String root,raw,dir,manifest,spine,part,finalPath,opf;
  Reader6 in;
  Writer6 out;
  uint32_t budget=48*MB6;
  uint8_t scratch[512];
  bool readAt(uint32_t p,void *q,unsigned n){
    return p<=zip.size() && n<=zip.size()-p && zip.seek(p,SeekSet) && zip.read((uint8_t*)q,n)==n;
  }
  bool directory(){
    uint32_t end=zip.size(),tail=0;
    if(end<22 || end>96*MB6)return false;
    for(unsigned k=0;k<140 && end>=22;k++){
      unsigned n=end<512?end:512;
      if(!readAt(end-n,scratch,n))return false;
      for(int j=int(n)-22;j>=0;--j){
        if(le32(scratch+j)==0x06054b50 && end-n+j+22+le16(scratch+j+20)==zip.size()){tail=end-n+j;break;}
      }
      if(tail || end<=512)break;
      end-=491;yield();
    }
    if(!tail||!readAt(tail,scratch,22)||le32(scratch+4))return fail6("Unsupported ZIP");
    uint32_t p=le32(scratch+16);unsigned count=le16(scratch+10);
    if(count>8192||p>tail)return fail6("Large ZIP directory");
    File f=SDFS.open(dir,"w");if(!f)return false;
    for(unsigned i=0;i<count;i++){
      if(!readAt(p,scratch,46)||le32(scratch)!=0x02014b50)return false;
      unsigned n=le16(scratch+28), skip=le16(scratch+30)+le16(scratch+32);
      Member6 m={0,le32(scratch+42),le32(scratch+20),le32(scratch+24),le32(scratch+16),le16(scratch+10)};
      if(le16(scratch+8)&1)m.method=999;
      if(n && n<512){
        if(!readAt(p+46,scratch,n))return false;
        m.hash=~crc6(~0u,scratch,n);
        if(f.write((uint8_t*)&m,sizeof m)!=sizeof m)return false;
      }
      p+=46+n+skip;if(p>tail)return false;yield();
    }
    f.close();return true;
  }
  uint32_t pathKey(const String &name){return ~crc6(~0u,(const uint8_t*)name.c_str(),name.length());}
  bool extract(uint32_t key,const String &target){
    Member6 m;bool found=false;
    {File f=SDFS.open(dir,"r");if(!f)return false;
     while(f.read((uint8_t*)&m,sizeof m)==sizeof m){if(m.hash==key){found=true;break;}yield();}}
    if(!found)return fail6("Missing EPUB chapter");
    if(m.method!=0 && m.method!=8)return fail6("DRM or unsupported ZIP");
    if(m.size>16*MB6 || m.size>budget || m.offset>=zip.size())return fail6("EPUB too large");
    budget-=m.size;
    if(!readAt(m.offset,scratch,30)||le32(scratch)!=0x04034b50)return false;
    uint32_t p=m.offset+30+le16(scratch+26)+le16(scratch+28);
    if(p>zip.size()||m.packed>zip.size()-p||!zip.seek(p,SeekSet))return false;
    Unpack6 *ptr=new(std::nothrow) Unpack6;
    if(!ptr)return fail6("Low memory");
    un6=ptr;
    bool ok=unzip(*ptr,m,target);
    delete ptr;un6=nullptr;
    return ok;
  }
  bool unzip(Unpack6 &u, const Member6 &m, const String &target){
    u.src=zip;u.dst=SDFS.open(target,"w+");
    if(!u.dst)return fail6("SD write failed");
    u.written=0;for(auto &base:u.olderBase)base=~0u;u.remain=m.packed;
    memset(&u.z,0,sizeof u.z);
    uzlib_uncompress_init(&u.z,u.part,32768);
    u.z.source_read_cb=input6;
    uint32_t crc=~0u;
    int rc=0;
    do{
      yield();unsigned n=0;
      if(m.method==8){
        u.z.dest_start=u.z.dest=u.part;u.z.dest_limit=u.part+sizeof u.part;
        rc=uzlib_uncompress(&u.z);
        if(rc<0||u.z.eof)return fail6("Invalid compressed data");
        n=u.z.dest-u.part;
      }else{
        n=u.remain<sizeof u.part?u.remain:sizeof u.part;
        if(n && u.src.read(u.part,n)!=n)return false;
        u.remain-=n;rc=u.remain?0:1;
      }
      if(n>m.size-u.written||(!n&&!rc))return false;
      if(n && (u.dst.position()!=u.written && !u.dst.seek(u.written,SeekSet)))return false;
      if(n && u.dst.write(u.part,n)!=n)return fail6("SD full");
      crc=crc6(crc,u.part,n);u.written+=n;
    }while(!rc);
    u.dst.flush();
    bool ok=u.written==m.size && u.dst.size()==m.size && ~crc==m.crc;
    u.dst.close();return ok || fail6("EPUB checksum error");
  }
  String tag,element;
  bool closeTag=false,emptyTag=false;
  static bool space6(int c){return c>=0 && c<=32;}
  bool parseTag(){
    tag="";int quote=0,c;bool comment=false;
    while((c=in.get())>=0){
      if(comment){
        if(c=='>' && tag.endsWith("--"))break;
        if(c=='-'){if(tag.length()<8)tag+='-';}else tag="!";
        continue;
      }
      if(!quote && c=='>')break;
      if(quote==c)quote=0;
      else if(!quote && (c==39||c==34))quote=c;
      if(tag.length()<1024)tag+=char(c);
      if(tag=="!--")comment=true;
    }
    if(c<0)return false;
    tag.trim();closeTag=tag.startsWith("/");emptyTag=tag.endsWith("/");
    unsigned i=closeTag?1:0,j=i;
    while(j<tag.length()&&!space6(tag[j])&&tag[j]!='/')j++;
    element=tag.substring(i,j);element=element.substring(element.lastIndexOf(':')+1);element.toLowerCase();
    return true;
  }
  String attr(const char *key){
    unsigned i=0,n=tag.length();
    while(i<n&&!space6(tag[i]))i++;
    while(i<n){
      while(i<n&&space6(tag[i]))i++;
      unsigned a=i;
      while(i<n&&!space6(tag[i])&&tag[i]!='=')i++;
      String name=tag.substring(a,i);
      while(i<n&&space6(tag[i]))i++;
      if(i>=n || tag[i++]!='=')continue;
      while(i<n&&space6(tag[i]))i++;
      if(i>=n)break;
      char q=tag[i++];if(q!=34 && q!=39)continue;
      a=i;while(i<n&&tag[i]!=q)i++;
      if(i<n && name==key){
        String v=tag.substring(a,i);v.replace("&amp;","&");v.replace("&apos;","'");v.replace("&quot;","\"");return v;
      }
      i++;
    }
    return "";
  }
  bool nextTag(){
    int c;while((c=in.get())>=0)if(c=='<')return parseTag();
    return false;
  }
  String resolve(String href){
    int idx=href.indexOf('#');if(idx>=0)href.remove(idx);
    idx=href.indexOf('?');if(idx>=0)href.remove(idx);
    String s;
    for(unsigned k=0;k<href.length();k++){
      if(href[k]=='%' && k+2<href.length() && isxdigit(href[k+1]) && isxdigit(href[k+2])){
        s+=char(strtol(href.substring(k+1,k+3).c_str(),nullptr,16));k+=2;
      }else s+=href[k];
    }
    if(!s.startsWith("/"))s=opf.substring(0,opf.lastIndexOf('/')+1)+s;
    String result;
    while(s.length()){
      int j=s.indexOf('/');if(j<0)j=s.length();
      String partName=s.substring(0,j);s.remove(0,j+1);
      if(!partName.length()||partName==".")continue;
      if(partName==".."){int slash=result.lastIndexOf('/');result=slash<0?String(""):result.substring(0,slash);}
      else{if(result.length())result+='/';result+=partName;}
    }
    return result;
  }
  bool plan(){
    if(!extract(pathKey("META-INF/container.xml"),raw)||!in.begin(raw))return false;
    while(nextTag())if(!closeTag && element=="rootfile"){opf=attr("full-path");break;}
    in.f.close();
    if(!opf.length()||!extract(pathKey(opf),raw)||!in.begin(raw))return fail6("EPUB package error");
    File a=SDFS.open(manifest,"w"),b=SDFS.open(spine,"w");
    if(!a||!b)return false;
    while(nextTag()){
      if(closeTag)continue;
      if(element=="item"){
        String id=attr("id"),href=attr("href"),mime=attr("media-type");
        if(!id.length()||!href.length())continue;
        Ref6 r={hash6(id),0};
        if(mime=="application/xhtml+xml"||mime=="text/html")r.path=pathKey(resolve(href));
        if(a.write((uint8_t*)&r,sizeof r)!=sizeof r)return false;
      }else if(element=="itemref"){
        uint32_t id=hash6(attr("idref"));
        if(b.write((uint8_t*)&id,4)!=4 || b.size()>16384)return false;
      }
    }
    in.f.close();return !in.bad&&b.size()>0;
  }
  bool pendingSpace=false,lineBreak=true;
  bool breakLine6(){
    pendingSpace=false;
    if(lineBreak)return true;
    lineBreak=true;return out.put(10);
  }
  bool emit(uint32_t cp){
    if(cp==0xfeff||cp==0xad)return true;
    if(cp<=32||cp==160||cp==0x202f){pendingSpace=!lineBreak;return true;}
    if(pendingSpace&&!out.put(32))return false;
    pendingSpace=false;lineBreak=false;
    if(cp>65535 || (cp>=0xd800 && cp<=0xdfff))cp='?';
    if(cp>=2048)return out.put(224|(cp>>12))&&out.put(128|((cp>>6)&63))&&out.put(128|(cp&63));
    if(cp>=128)return out.put(192|(cp>>6))&&out.put(128|(cp&63));
    return out.put(cp);
  }
  bool entity(){
    String e;
    for(int i=0;i<18;i++){
      int c=in.get();if(c<0)return false;
      if(c==';')break;e+=char(c);
    }
    if(e.startsWith("#x")||e.startsWith("#X"))return emit(strtoul(e.c_str()+2,nullptr,16));
    if(e.startsWith("#"))return emit(strtoul(e.c_str()+1,nullptr,10));
    if(e=="amp")return emit('&');
    if(e=="lt")return emit('<');
    if(e=="gt")return emit('>');
    if(e=="quot"||e=="laquo"||e=="raquo"||e=="ldquo"||e=="rdquo")return emit(34);
    if(e=="apos"||e=="rsquo")return emit(39);
    if(e=="mdash"||e=="ndash")return emit('-');
    if(e=="hellip")return emit('.')&&emit('.')&&emit('.');
    if(e=="shy")return true;
    return emit(' ');
  }
  bool text(const String &src,bool fb){
    if(!in.begin(src))return false;
    bool body=false,cp1251=false,found=false;
    int c,hide=0;
    while((c=in.get())>=0){
      if(c=='<'){
        if(!parseTag())return fail6("Malformed XML");
        if(element=="?xml"){
          tag.toLowerCase();String enc=attr("encoding");
          cp1251=enc=="windows-1251"||enc=="cp1251";
          if(enc.length()&&!cp1251&&enc!="utf-8"&&enc!="utf8"&&enc!="us-ascii")return fail6("Unsupported encoding");
        }
        if(element=="body"){
          body=!closeTag;found=true;
          if(!breakLine6())return false;
        }
        if(!body)continue;
        if(element=="script"||element=="style"||element=="svg"||element=="binary"){
          if(!emptyTag){if(!closeTag)hide++;else if(hide)hide--;}
        }
        if(hide)continue;
        if(element=="p"||element=="br"||element=="section"||element=="div"||element=="li"||element=="v"||element=="subtitle"||element=="text-author"||element=="empty-line"||element=="tr"||element=="td"||(element.length()==2&&element[0]=='h'&&element[1]>='1'&&element[1]<='6')){
          if(!breakLine6())return false;
        }
        continue;
      }
      if(!body||hide)continue;
      if(c=='&'){if(!entity())return false;continue;}
      if(c>=128){
        if(cp1251)c=c>=192?0x410+c-192:c==168?0x401:c==184?0x451:c==171||c==187?34:c==150||c==151?45:32;
        else{
          int n=c<194?-1:c<224?1:c<240?2:c<245?3:-1;
          if(n<0)return fail6("Expected UTF-8");
          c&=63>>n;
          while(n--){int x=in.get();if(x<0||(x&192)!=128)return fail6("Invalid UTF-8");c=(c<<6)|(x&63);}
        }
      }
      if(!emit(c))return false;
    }
    in.f.close();
    return !in.bad && breakLine6() && (found||!fb);
  }
  bool epub(const String &src){
    zip=SDFS.open(src,"r");if(!zip)return fail6("SD reopen failed");
    if(!directory())return fail6("ZIP directory error");
    status7("Reading chapter list");
    if(!plan())return fail6("EPUB structure error");
    File order=SDFS.open(spine,"r"),items=SDFS.open(manifest,"r");
    if(!order||!items)return false;
    uint32_t id;unsigned count=0,chapters=order.size()/4;uint32_t last=millis();
    while(order.read((uint8_t*)&id,4)==4){
      ++count;
      Ref6 r;bool ok=false;
      if(!items.seek(0,SeekSet))return false;
      while(items.read((uint8_t*)&r,sizeof r)==sizeof r){
        if(r.id==id){ok=true;break;}yield();
      }
      if(!ok)return fail6("Missing spine item");
      if(!r.path)continue;
      if(millis()-last>3500){
        status7("Chapter "+String(count)+" / "+String(chapters));
        last=millis();
      }
      if(!extract(r.path,raw))return fail6("Chapter unzip error");
      if(!text(raw,false))return fail6("Chapter text error");
    }
    zip.close();return count==chapters;
  }
  bool convert(const String &src,bool fb){
    if(!out.begin(part))return fail6("Cannot write SD cache");
    bool ok=fb?text(src,true):epub(src);
    in.f.close();zip.close();
    if(!ok || !out.total || !out.finish()){out.f.close();return fail6("Book import failed");}
    if(!SDFS.rename(part.c_str(),finalPath.c_str()))return fail6("SD cache error");
    return true;
  }
  bool openBook(const String &src,bool fb,File &file){
    if(!file||!file.size()||file.size()>96*MB6)return fail6("File size error");
    uint32_t size=file.size(),crc=~0u;
    for(unsigned i=0;i<3;i++){
      unsigned n=size<512?size:512;
      if(!file.seek((size-n)*i/2,SeekSet)||file.read(scratch,n)!=n)return false;
      crc=crc6(crc,scratch,n);
    }
    file.close();
    root="/.ReaderB6/";
    finalPath=root+String(hash6(src),HEX)+"-"+String(crc^size,HEX)+".dat";
    if(!SDFS.exists(finalPath)){
      if(!SDFS.exists("/.ReaderB6"))SDFS.mkdir("/.ReaderB6");
      String tmp=root+"tmp"+String(micros(),HEX);
      raw=tmp+".xml";dir=tmp+".dir";manifest=tmp+".map";spine=tmp+".seq";part=tmp+".tmp";
      if(SDFS.exists(raw)||SDFS.exists(dir)||SDFS.exists(manifest)||SDFS.exists(spine)||SDFS.exists(part))return false;
      status7(fb?"Reading FB2":"Reading EPUB directory");
      bool ok=convert(src,fb);
      in.f.close();out.f.close();zip.close();
      SDFS.remove(raw);SDFS.remove(dir);SDFS.remove(manifest);SDFS.remove(spine);
      if(!ok){SDFS.remove(part);return false;}
    }
    file=SDFS.open(finalPath,"r");
    return file&&file.size()&&file.size()<=10*MB6;
  }
};
static bool open6(const String &src,File &file){
  error6=nullptr;
  String ext=src.substring(src.lastIndexOf('.')+1);ext.toLowerCase();
  actual8=src; if(ext=="txt")return true;
  if(ext!="epub"&&ext!="fb2")return fail6("Unsupported format");
  Book6 *book=new(std::nothrow) Book6;
  if(!book)return fail6("Low memory");
  bool ok=book->openBook(src,ext=="fb2",file);
  if(ok)actual8=book->finalPath;delete book;return ok;
}
}
