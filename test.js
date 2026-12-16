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
h.webviewclosed(e);assert.deepEqual(msg.Bands,[0,5,100,5,160,1,5,100,5,160]);
ok=false;msg=null;h.webviewclosed(e);assert.equal(msg.Bands.length,10);console.log('OK');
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
