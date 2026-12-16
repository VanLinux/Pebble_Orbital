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
 for(int h=0;h<24;h++){
 graphics_context_set_stroke_color(c,ink);
 graphics_draw_line(c,point(h*60,56),point(h*60,58));
 if(h%3==0){
 char b[4];snprintf(b,sizeof b,"%d",h);
 GPoint p=point(h*60,65);
 graphics_draw_text(c,b,fonts_get_system_font(FONT_KEY_GOTHIC_14_BOLD),GRect(p.x-10,p.y-9,20,18),0,GTextAlignmentCenter,NULL);
 }}
 if(day==(1900+t.tm_year)*10000+(1+t.tm_mon)*100+t.tm_mday && n>0 && n<=6){
 int w=32/n;
 for(int i=0;i+4<len;i+=5){
 int k=data[i],a=data[i+1]*256+data[i+2],b=data[i+3]*256+data[i+4];
 if(k>=n||a>=b||b>1440)continue;
 int r=55-w*k;
 graphics_context_set_fill_color(c,colors[k]);
 graphics_fill_radial(c,GRect(72-r,84-r,2*r,2*r),GOvalScaleModeFitCircle,w-1,a*TRIG_MAX_ANGLE/1440,b*TRIG_MAX_ANGLE/1440);
 }}
 int m=t.tm_hour*60+t.tm_min;
 graphics_context_set_stroke_color(c,bg);
 graphics_context_set_stroke_width(c,4);
 graphics_draw_line(c,point(m,23),point(m,60));
 graphics_context_set_text_color(c,accent);
 graphics_context_set_stroke_color(c,accent);
 graphics_context_set_stroke_width(c,2);
 graphics_draw_line(c,point(m,23),point(m,60));
 char clock[6];strftime(clock,sizeof clock,"%H:%M",&t);
 graphics_draw_text(c,clock,fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD),GRect(47,71,50,25),0,GTextAlignmentCenter,NULL);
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
 const char *sky[]={"--","SOL","NUBES","LLUVIA"};
 graphics_draw_text(c,sky[now-forecast<5400?prefs[3]%4:0],small,GRect(2,150,48,18),0,GTextAlignmentLeft,NULL);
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
