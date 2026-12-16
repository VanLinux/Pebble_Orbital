#include <pebble.h>
static uint8_t prefs[4]={0,0,15,0};
static time_t forecast;
static void changed(bool connected){layer_mark_dirty(window_get_root_layer(window_stack_get_top_window()));}
static Window *win;
static Layer *face;
static uint8_t data[240];
static int len,day,n;
static GPoint point(int m,int r){
 int a=m*TRIG_MAX_ANGLE/1440;
 return GPoint(72+r*sin_lookup(a)/TRIG_MAX_RATIO,84-r*cos_lookup(a)/TRIG_MAX_RATIO);
}
static void draw(Layer*l,GContext*c){
 time_t now=time(NULL);
 struct tm t=*localtime(&now);
 bool light=prefs[0];
 GColor bg=light?GColorWhite:GColorBlack;
 GColor ink=light?GColorBlack:GColorWhite;
 graphics_context_set_fill_color(c,bg);
 graphics_fill_rect(c,layer_get_bounds(l),0,GCornerNone);
 GColor accents[]={ink, light?GColorFromHEX(0xaa5500):GColorFromHEX(0xffaa00),
 light?GColorFromHEX(0x005555):GColorFromHEX(0x55ffff),
 light?GColorFromHEX(0x550055):GColorFromHEX(0xffaaff),
 light?GColorFromHEX(0x005500):GColorFromHEX(0xaaff55)};
 GColor accent=accents[prefs[1]%5];
 GColor colors[]={GColorFromHEX(0xffaa00),GColorFromHEX(0x55aaaa),GColorFromHEX(0xaaff55),GColorFromHEX(0xff5555),GColorFromHEX(0xffaaff),GColorFromHEX(0x55aaff)};
 graphics_context_set_text_color(c,ink);
 bool half=prefs[2]&16, ticks=!(prefs[2]&32), labels=!(prefs[2]&64);
 int scale=half?2:1,base=half&&t.tm_hour>=12?720:0;
 int outer=(labels?58:71)-(ticks?4:0);
 for(int h=0;h<24/scale;h++){
 graphics_context_set_stroke_color(c,ink);
 if(ticks)graphics_draw_line(c,point(h*60*scale,outer+1),point(h*60*scale,outer+4));
 if(labels && h%3==0){
 char b[4];snprintf(b,sizeof b,"%d",half&&!h?12:h);
 GPoint p=point(h*60*scale,65);
 graphics_draw_text(c,b,fonts_get_system_font(FONT_KEY_GOTHIC_14_BOLD),GRect(p.x-10,p.y-9,20,18),0,GTextAlignmentCenter,NULL);
 }}
 if(day==(1900+t.tm_year)*10000+(1+t.tm_mon)*100+t.tm_mday && n>0 && n<=6){
 int span=outer-23;
 for(int i=0;i+4<len;i+=5){
 int color=data[i]>>4,k=data[i]&15,a=data[i+1]*256+data[i+2],b=data[i+3]*256+data[i+4];
 if(color>=6||k>=n||a>=b||b>1440)continue;
 a=(a-base)*scale;b=(b-base)*scale;
 if(a<0)a=0;
 if(b>1440)b=1440;
 if(b<=a)continue;
 int r=outer-span*k/n;
 int w=r-(outer-span*(k+1)/n);
 graphics_context_set_fill_color(c,colors[color]);
 graphics_fill_radial(c,GRect(72-r,84-r,2*r,2*r),GOvalScaleModeFitCircle,w-1,a*TRIG_MAX_ANGLE/1440,b*TRIG_MAX_ANGLE/1440);
 }}
 int m=(t.tm_hour*60+t.tm_min-base)*scale;
 graphics_context_set_stroke_color(c,bg);
 graphics_context_set_stroke_width(c,4);
 graphics_draw_line(c,point(m,23),point(m,outer+1));
 graphics_context_set_text_color(c,accent);
 graphics_context_set_stroke_color(c,accent);
 graphics_context_set_stroke_width(c,2);
 graphics_draw_line(c,point(m,23),point(m,outer+1));
 char clock[6];strftime(clock,sizeof clock,half?"%I:%M":"%H:%M",&t);
 if(half)graphics_draw_text(c,t.tm_hour<12?"AM":"PM",fonts_get_system_font(FONT_KEY_GOTHIC_14_BOLD),GRect(59,86,26,17),0,GTextAlignmentCenter,NULL);
 graphics_draw_text(c,clock,fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD),GRect(47,half?66:71,50,25),0,GTextAlignmentCenter,NULL);
 graphics_context_set_stroke_width(c,1);
 graphics_context_set_stroke_color(c,ink);
 graphics_context_set_text_color(c,ink);
 GFont small=fonts_get_system_font(FONT_KEY_GOTHIC_14_BOLD);
 char buf[14];
 if(prefs[2]&1){
 const char *months[]={"ENE","FEB","MAR","ABR","MAY","JUN","JUL","AGO","SEP","OCT","NOV","DIC"};
 snprintf(buf,sizeof buf,"%d %s",t.tm_mday,months[t.tm_mon]);
 graphics_draw_text(c,buf,small,GRect(2,0,48,18),0,GTextAlignmentLeft,NULL);
 }
 if(prefs[2]&2){
 snprintf(buf,sizeof buf,"%d%%",battery_state_service_peek().charge_percent);
 graphics_draw_text(c,buf,small,GRect(99,0,43,18),0,GTextAlignmentRight,NULL);
 }
 if(prefs[2]&4){
 int sky=now-forecast<5400?prefs[3]%4:0;
 graphics_context_set_fill_color(c,ink);
 graphics_context_set_stroke_width(c,2);
 if(sky==1){
 graphics_fill_circle(c,GPoint(15,154),5);
 for(int i=0;i<8;i++){
 int a=i*TRIG_MAX_ANGLE/8;
 int x=cos_lookup(a),y=sin_lookup(a);
 graphics_draw_line(c,GPoint(15+8*x/TRIG_MAX_RATIO,154+8*y/TRIG_MAX_RATIO),GPoint(15+11*x/TRIG_MAX_RATIO,154+11*y/TRIG_MAX_RATIO));
 }
 }else if(sky){
 int y=sky==3?152:156;
 graphics_fill_circle(c,GPoint(9,y),5);
 graphics_fill_circle(c,GPoint(16,y-3),7);
 graphics_fill_circle(c,GPoint(23,y),5);
 graphics_fill_rect(c,GRect(9,y,15,6),0,GCornerNone);
 if(sky==3)for(int x=10;x<=24;x+=7)graphics_draw_line(c,GPoint(x,160),GPoint(x-2,164));
 }else graphics_draw_line(c,GPoint(8,156),GPoint(21,156));
  }
 if(prefs[2]&8){
 bool on=connection_service_peek_pebble_app_connection();
 if(!on)graphics_context_set_text_color(c,light?GColorDarkCandyAppleRed:GColorSunsetOrange);
 graphics_draw_text(c,on?"BT OK":"BT X",small,GRect(97,150,45,18),0,GTextAlignmentRight,NULL);
 }
}
static void receive(DictionaryIterator*d,void*x){
 Tuple *p=dict_find(d,MESSAGE_KEY_Prefs);
 if(p && p->length==4){
 memcpy(prefs,p->value->data,4);
 forecast=time(NULL);
 persist_write_data(4,prefs,4);persist_write_int(5,forecast);
 layer_mark_dirty(face);
 }
 Tuple *a=dict_find(d,MESSAGE_KEY_Day),*b=dict_find(d,MESSAGE_KEY_Bands),*f=dict_find(d,MESSAGE_KEY_Count);
 if(!a||!b||!f||b->length>sizeof data)return;
 day=a->value->int32;n=f->value->int32;len=b->length;
 memcpy(data,b->value->data,len);
 persist_write_data(1,data,len);persist_write_int(2,day);persist_write_int(3,n);
 layer_mark_dirty(face);
}
static void tick(struct tm*t,TimeUnits u){layer_mark_dirty(face);}
int main(void){
 win=window_create();window_set_background_color(win,GColorBlack);
 face=window_get_root_layer(win);layer_set_update_proc(face,draw);
 persist_read_data(4,prefs,4);forecast=persist_read_int(5);
 len=persist_read_data(1,data,sizeof data);day=persist_read_int(2);n=persist_read_int(3);
 app_message_register_inbox_received(receive);app_message_open(512,64);
 tick_timer_service_subscribe(MINUTE_UNIT,tick);
 window_stack_push(win,false);connection_service_subscribe((ConnectionHandlers){.pebble_app_connection_handler=changed});
 app_event_loop();connection_service_unsubscribe();
 tick_timer_service_unsubscribe();window_destroy(win);
}
