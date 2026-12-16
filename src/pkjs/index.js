var I=require('./ical'), urls=JSON.parse(localStorage.urls||'[]'), generation=0;
var cfg=JSON.parse(localStorage.options||'[0,0,15,19.43,-99.13]');
var revision=0;
function weather(){
 var rev=++revision;
 function notify(code,left){
 if(rev!==revision)return;
 Pebble.sendAppMessage({Prefs:cfg.slice(0,3).concat([code])},function(){},function(){
 if(left)setTimeout(function(){notify(code,left-1);},2000);
 });
 }
 if(!(cfg[2]&4))return notify(0,3);
 var req=new XMLHttpRequest();
 req.open('GET','https://api.open-meteo.com/v1/forecast?latitude='+cfg[3]+'&longitude='+cfg[4]+'&hourly=weather_code&forecast_hours=3',true);
 req.onload=function(){
 try{
 var codes=JSON.parse(req.responseText).hourly.weather_code;
 if(!codes.length||codes[0]===null)return;
 notify(codes.some(function(c){return c>=51;})?3:codes[0]<=1?1:2,3);
 }catch(ignore){}
 };
 req.send();
}
function today(){
 var d=new Date();d.setHours(0,0,0,0);return d;
}
function parse(text,start){
 if(!/END:VCALENDAR/i.test(text))throw Error('ICS');
 var cal=new I.Component(I.parse(text)), result=[],exceptions=[];
 cal.getAllSubcomponents('vtimezone').forEach(function(z){I.TimezoneService.register(z);});
 var events=cal.getAllSubcomponents('vevent');
 events.forEach(function(e){if(e.hasProperty('recurrence-id'))exceptions.push(e);});
 function ms(t){
 if(t.zone===I.Timezone.localTimezone)return new Date(t.year,t.month-1,t.day,t.hour,t.minute,t.second).getTime();
 return t.toJSDate().getTime();
 }
 var end=+start+86400000;
 events.forEach(function(e){
 if(e.hasProperty('recurrence-id')||e.getFirstPropertyValue('status')==='CANCELLED')return;
 var ev=new I.Event(e,{exceptions:exceptions.filter(function(x){return x.getFirstPropertyValue('uid')===e.getFirstPropertyValue('uid');})});
 if(ev.startDate.isDate)return;
 var it=ev.iterator(),t;
 for(var i=0;i<20000&&(t=it.next());i++){
 if(ms(t)>=end)break;
 var o=ev.getOccurrenceDetails(t),a=ms(o.startDate),b=ms(o.endDate);
 if(b>+start&&a<end&&b>a&&o.item.component.getFirstPropertyValue('status')!=='CANCELLED')
 result.push([Math.max(0,Math.floor((a-start)/60000)),Math.min(1440,Math.ceil((b-start)/60000))]);
 }
 });
 return result;
}
function sync(){
 var id=++generation,d=today(),day=d.getFullYear()*10000+(d.getMonth()+1)*100+d.getDate(),active=urls.filter(Boolean).length,left=active,rows=[];
 function send(retries){
 if(id!==generation)return;
 var bytes=[];
 rows.sort(function(a,b){return a[1]-b[1];}).slice(0,48).forEach(function(r){
 bytes.push(r[0],r[1]>>8,r[1]&255,r[2]>>8,r[2]&255);
 });
 Pebble.sendAppMessage({Day:day,Count:active,Bands:bytes.length?bytes:[0]},function(){},function(){if(retries)setTimeout(function(){send(retries-1);},3000);});
 }
 if(!left)send(2);
 var ring=0;
 urls.forEach(function(url,k){
 if(!url)return;
 var slot=(k<<4)|ring++;
 var x=new XMLHttpRequest(),done=false,key='cache'+k;
 function finish(ok){
 if(done||id!==generation)return;
 done=true;
 var cache=JSON.parse(localStorage[key]||'{}');
 try{
 if(ok&&x.status===200){
 var items=parse(x.responseText,d);
 cache={day:day,items:items};localStorage[key]=JSON.stringify(cache);
 localStorage['status'+k]='OK '+new Date().toLocaleString();
 }else throw Error();
 }catch(err){localStorage['status'+k]='Error de descarga o formato';}
 if(cache.day===day)cache.items.forEach(function(pair){rows.push([slot,pair[0],pair[1]]);});
 if(!--left)send(2);
 }
 try{x.open('GET',url,true);x.onload=function(){finish(true);};x.onerror=function(){finish(false);};x.send();setTimeout(function(){finish(false);},30000);}catch(e){finish(false);}
 });
}
Pebble.addEventListener('ready',function(){
 weather();setInterval(weather,3600000);sync();var last=+today(),ticks=0;
 setInterval(function(){if(last!==+today()||++ticks>=15){ticks=0;last=+today();sync();}},60000);
});
Pebble.addEventListener('showConfiguration',function(){
 var html='<meta name="viewport" content="width=device-width,initial-scale=1"><meta charset="utf-8"><style>body{background:#282828;color:#ebdbb2;font:16px sans-serif;margin:22px}input,button{width:100%;padding:12px;background:#3c3836;color:#ebdbb2;border:1px solid #928374;margin:6px 0}button{background:#fabd2f;color:black;font-weight:bold}small{display:block;margin-bottom:14px}</style><h2>Órbita · 1.2</h2>Pega enlaces privados iCal HTTPS. <p>';
 function select(id,labels,index){
 return '<select style="padding:8px;margin:8px" id="'+id+'">'+labels.map(function(v,i){return '<option '+(i===index?'selected':'')+'>'+v+'</option>';}).join('')+'</select><br>';
 }
 html=html.split('Pega enlaces')[0]+'Fondo '+select('theme',['Negro','Blanco'],cfg[0])+'Hora y aguja '+select('tone',['Contraste','Ámbar','Turquesa','Morado','Verde'],cfg[1])+'<br>Formato '+select('period',['24 horas','12 horas (AM/PM)'],(cfg[2]>>4)&1)+'<br>Dial '+select('dial',['Rayas y números','Solo números','Solo rayas','Limpio'],cfg[2]>>5)+'<h3>Esquinas</h3>';
 ['Día y mes','Batería','Clima','Conexión'].forEach(function(label,i){
 html+='<label><input style="width:auto" id="b'+i+'" type=checkbox '+(cfg[2]&(1<<i)?'checked':'')+'> '+label+'</label><br>';
 });
 html+='<p>Clima · Ciudad de México por defecto. Al activar, se envían estas coordenadas a Open-Meteo cada hora.</p>Latitud<input id="lat" type=number step=any value="'+cfg[3]+'">Longitud<input id="lon" type=number step=any value="'+cfg[4]+'"><h3>Calendarios</h3>Pega enlaces privados iCal HTTPS. Cada fila conserva su color aunque dejes espacios.<p>';
 ['Amarillo','Turquesa','Verde','Rojo','Morado','Azul'].forEach(function(name,k){
 html+=name+'<input type=password class="feed" placeholder="https://…" value="'+(urls[k]||'').replace(/&/g,'&amp;').replace(/"/g,'&quot;').replace(/</g,'&lt;')+'"><small>'+(localStorage['status'+k]||'')+'</small>';
 });
 html+='<button onclick="save()">Guardar y sincronizar</button><script>function save(){var a=[],v=document.querySelectorAll(".feed");for(var i=0;i<v.length;i++){var u=v[i].value.trim().replace(/^webcal:/i,"https:");if(u&&!/^https:\\/\\/[^\\s]+$/i.test(u))return alert("Revisa la fila "+(i+1));a.push(u)}function el(k){return document.getElementById(k)}var mask=(el("period").selectedIndex<<4)|(el("dial").selectedIndex<<5);for(i=0;i<4;i++)if(el("b"+i).checked)mask|=1<<i;var lat=parseFloat(el("lat").value),lon=parseFloat(el("lon").value);if(!(Math.abs(lat)<=90&&Math.abs(lon)<=180))return alert("Revisa las coordenadas");a={urls:a,options:[el("theme").selectedIndex,el("tone").selectedIndex,mask,lat,lon]};location.href="pebblejs://close#"+encodeURIComponent(JSON.stringify(a))}</script>';
 html+='<details><summary>Funcionamiento y créditos</summary><p>24 h desde medianoche o 12 h del bloque actual (AM/PM). Cada calendario ocupa un anillo. La aguja marca la hora. Sincronización cada 15 minutos. BT X indica desconexión. La nube con gotas señala precipitación prevista en tres horas. Sin datos aparece --.</p><p>Órbita 1.2 · Héctor Alonso Benítez García (VanLinux) · GNU GPLv3</p><a style="color:#fabd2f" href="https://github.com/VanLinux/Pebble_Orbital" rel="noreferrer">github.com/VanLinux/Pebble_Orbital</a><p>Pronóstico adaptado de Open-Meteo · CC BY 4.0 · open-meteo.com</p></details>';
 Pebble.openURL('data:text/html;charset=utf-8,'+encodeURIComponent(html));
});
Pebble.addEventListener('webviewclosed',function(e){
 if(!e.response||e.response==='CANCELLED')return;
 var a;try{a=JSON.parse(e.response);}catch(err){a=JSON.parse(decodeURIComponent(e.response));}
 if(a.options){
 cfg=a.options;a=a.urls;localStorage.options=JSON.stringify(cfg);
 revision++;
 Pebble.sendAppMessage({Prefs:cfg.slice(0,3).concat([0])},function(){weather();},weather);
 }
 if(!Array.isArray(a)||a.length>6||a.some(function(u){return u&&!/^https:\/\//i.test(u);}))return;
 for(var k=0;k<6;k++)if(a[k]!==urls[k]){localStorage.removeItem('cache'+k);localStorage.removeItem('status'+k);}
 urls=a;localStorage.urls=JSON.stringify(a);sync();
});
