// Turn the film's custom title contours into two responsive vector prints.
const fs=require('node:fs'), path=require('node:path');
process.chdir(path.join(__dirname,'../..'));
const font=fs.readFileSync('tools/reel/lettering.hpp','utf8');
const shapes={};
for (const m of font.matchAll(/case '(.)': return \{(\d+),(.+?);/gs)) {
  let outer=m[3].trim().slice(0,-1).replaceAll('{','[').replaceAll('}',']');
  shapes[m[1]]={width:Number(m[2]), paths:JSON.parse(outer)};
}
function line(word,x,y,xscale,yscale,space,slant) {
  let d='';
  for(const c of word) {
    let {paths,width}=shapes[c];
    d+=paths.map(path=>'M'+path.map(([u,v])=>
      [x+xscale*u+(100-v)*slant,y+v*yscale].map(f=>+f.toFixed(2)).join(' ')).join('L')+'Z').join('');
    x+=(width+space)*xscale;
  }
  return d;
}
let seed=1986;
function r(){return (seed=(Math.imul(1664525,seed)+1013904223)>>>0)/4294967296}
function scratch(count){
  let d='';
  for(let i=0;i<count;i++){
    const x=~~(r()*574),y=~~(r()*257),w=+(.28+Math.pow(r(),5)*3.6).toFixed(1),h=+(.32+r()*1.3).toFixed(1);
    d+='M'+x+' '+y+'l'+w+' -'+h+' -'+(w*.83).toFixed(1)+' '+(h*1.55).toFixed(1)+'z';
  }
  return d;
}
function svg(w,h,contents) {return '<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" viewBox="0 0 '+w+' '+h+'"><title>Dead Current</title>'+contents+'</svg>\n'}
const title=line('DEAD',17,5,1.12,1.16,5.7,.15)+line('CURRENT',5,131,1,1.16,5.8,.15);
const wear=scratch(1100);
fs.writeFileSync('docs/media/title.svg',svg(552,256,
  '<defs><path id="type" fill-rule="evenodd" d="'+title+'"/><mask id="wear"><path fill="#fff" d="M0 0H552V256H0Z"/><path d="'+wear+'"/>'+
  '<path d="M0 86l107 -3 -80 4zm290 88l145 1 -82 1zM0 169l104 -4 -47 3zm50 -3l76 -2 -54 3zM180 26l70 -3 -36 3zM264 210l190 -9 -112 7zM0 237l118 -4 -89 5zM386 145l142 -4 -45 3z"/></mask></defs>'+
  '<g mask="url(#wear)"><use xlink:href="#type" x="-3" y="1.4" fill="#41e2c2"/><use xlink:href="#type" x="3.8" y="3" fill="#fe225c"/><use xlink:href="#type" fill="#f6f3df"/></g>'));
fs.writeFileSync('docs/media/wordmark.svg',svg(887,106,'<path fill="#f5f3e7" fill-rule="evenodd" d="'+line('DEAD CURRENT',2,3,1,1,6,.115)+'"/>'));
fs.writeFileSync('docs/media/mark.svg',svg(56,56,'<path fill="#ff3369" d="M0 49 13 7l11-4-7 24h8l8-24h10l-7 21h7l5-17 8-2-13 42-12 6 6-20h-7l-6 20H13l7-18h-7L9 48z"/>'));
