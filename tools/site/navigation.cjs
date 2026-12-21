// The primary row is the same size and order on every page. Page-specific
// controls live in the subbar below it, outside this generated block.
'use strict';
const fs=require('node:fs');
const path=require('node:path');
const destinations=[
  ['home','The game','M3 11 12 3l9 8v10h-6v-7H9v7H3Z'],
  ['atlas','Field Atlas','M2 5l7-3 6 3 7-3v17l-7 3-6-3-7 3ZM9 2v17M15 5v17'],
  ['armoury','Armoury','M2 6h20v13H2zM8 6V3h8v3M2 11h20M7 10v3M17 10v3'],
  ['world-builder','World Builder','M12 2 1 8l11 6 11-6ZM2 12l10 6 10-6M2 16l10 6 10-6']
];
const pages=[...destinations.map(([id])=>id),'play'];
const page=id=>id==='home'?'index.html':id+'/index.html';
function links(here,space) {
  const prefix=here==='home'?'':'../';
  const current=id=>id===here?' aria-current="page"':'';
  const svg=icon=>'<svg viewBox="0 0 24 24" aria-hidden="true"><path d="'+icon+'"/></svg>';
  const rows=destinations.map(([id,label,icon])=>{
    let url=prefix+page(id);
    if(id==='home')url=(here==='home'?'':url)+'#overview';
    if(id==='world-builder'&&here===id)url='#overview';
    return '      <a class="to-'+id+'" href="'+url+'"'+current(id)+'>'+svg(icon)+label+'</a>';
  });
  return [
    '<!-- Site navigation -->',
    '<div class="site-bar">',
    '  <a class="site-brand" href="'+(here==='home'?'#overview':'../index.html')+'" aria-label="Dead Current home"><img src="'+prefix+'media/mark.svg" alt=""><img src="'+prefix+'media/wordmark.svg" alt="Dead Current"></a>',
    '  <div class="destinations">',
    '    <button type="button" id="menu" aria-expanded="false" aria-controls="nav" aria-label="Open navigation"><span>Menu</span><i aria-hidden="true"></i></button>',
    '    <nav id="nav" aria-label="Main">',
    ...rows,
    '    </nav>',
    '  </div>',
    '  <a class="to-play"'+current('play')+' href="'+(here==='play'?'#stage':prefix+page('play'))+'">Play demo '+svg('M5 19 19 5M5 5h14v14')+'</a>',
    '</div>',
    '<!-- /Site navigation -->'
  ].join('\n'+space);
}
for(const id of pages){
  const file=path.resolve(__dirname,'../../docs',page(id));
  const src=fs.readFileSync(file,'utf8');
  const pattern=/^( *)<!-- Site navigation -->[^]*?<!-- \/Site navigation -->/gm;
  const matches=[...src.matchAll(pattern)];
  if(matches.length!==1)throw Error('Missing or repeated navigation in '+file);
  const output=src.replace(pattern,(_,space)=>space+links(id,space));
  if(output===src)continue;
  if(process.argv.includes('--check'))throw Error('Run node tools/site/navigation.cjs for '+file);
  fs.writeFileSync(file,output);
}
