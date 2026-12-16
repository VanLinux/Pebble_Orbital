var assert=require('assert'),h={},msg,ok=true;
global.localStorage={removeItem:function(k){delete this[k];}};
global.Pebble={addEventListener:function(k,f){h[k]=f;},sendAppMessage:function(m){msg=m;},openURL:function(u){new Function(decodeURIComponent(u).split('<script>')[1].split('</script>')[0]);}};
global.setTimeout=function(){};
var d=new Date();d.setDate(d.getDate()-7);
var date=d.getFullYear()+('0'+(d.getMonth()+1)).slice(-2)+('0'+d.getDate()).slice(-2);
global.XMLHttpRequest=function(){this.open=function(){};this.send=function(){
this.responseText='BEGIN:VCALENDAR\nBEGIN:VEVENT\nUID:a\nDTSTART:'+date+'T230000\nDURATION:PT2H\nRRULE:FREQ=WEEKLY\nEND:VEVENT\nEND:VCALENDAR';
this.status=ok?200:500;this.onload();};};
require('./build/pebble-js-app.js');
h.showConfiguration();
var e={response:'["https://example.org/a","https://example.org/b"]'};
h.webviewclosed(e);assert.deepEqual(msg.Bands,[0,5,100,5,160,17,5,100,5,160]);
ok=false;msg=null;h.webviewclosed(e);assert.equal(msg.Bands.length,10);console.log('OK');
ok=true;
var feeds=['','','https://example.org/g','','','https://example.org/b'];
var loc={},doc={querySelectorAll:function(){return feeds.map(function(value){return {value:value};});},
getElementById:function(id){return {value:1,checked:true,selectedIndex:id==='dial'?3:1};}};
global.Pebble.openURL=function(u){
 var script=decodeURIComponent(u).split('<script>')[1].split('</script>')[0];
 new Function('document','location',script+';save()')(doc,loc);
};
h.showConfiguration();
var saved=JSON.parse(decodeURIComponent(loc.href.split('#')[1]));
assert.deepEqual(saved.urls,feeds);
assert.equal(saved.options[2],127);
h.webviewclosed({response:JSON.stringify(saved)});
assert.equal(msg.Count,2);
assert.deepEqual(msg.Bands,[32,5,100,5,160,81,5,100,5,160]);
assert.deepEqual(JSON.parse(localStorage.urls),feeds);
console.log('Colores y dial OK');
var prefs;
global.Pebble.sendAppMessage=function(m,ok){if(m.Prefs)prefs=m.Prefs;ok();};
[0,3,61].forEach(function(code,i){
 global.XMLHttpRequest=function(){this.open=function(){};this.send=function(){
 this.responseText=JSON.stringify({hourly:{weather_code:[code,0,0]}});this.onload();
 };};
 h.webviewclosed({response:JSON.stringify({urls:[],options:[1,4,15,19.43,-99.13]})});
 assert.deepEqual(prefs,[1,4,15,i+1]);
});
console.log('Ajustes y clima OK');
