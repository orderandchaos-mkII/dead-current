// Render the same set of links into every page. They work from disk, before
// JavaScript starts and under the /dead-current/ project prefix on Pages.
'use strict';
const fs=require('node:fs');
const path=require('node:path');
const destinations=[
  ['home','Game overview','M3 11 12 3l9 8v10h-6v-7H9v7H3Z'],
  ['atlas','Field Atlas','M2 5l7-3 6 3 7-3v17l-7 3-6-3-7 3ZM9 2v17M15 5v17'],
  ['armoury','Armoury','M2 6h20v13H2zM8 6V3h8v3M2 11h20M7 10v3M17 10v3'],
  ['world-builder','World Builder','M12 2 1 8l11 6 11-6ZM2 12l10 6 10-6M2 16l10 6 10-6']
];
const chapters=[
  ['game','How to play'],['world','Story &amp; districts'],['archive','District files'],
  ['horrors','The Horrors'],['gear','Equipment'],['media','Media']
];
const pages=['home','atlas','armoury','world-builder','play'];
const page=id=>id==='home'?'index.html':id+'/index.html';
function links(here,space) {
  const compact=['armoury','atlas','play'].includes(here);
  const tag=compact?'div':'nav';
  const prefix=here==='home'?'':'../';
  const home=here==='home'?'':prefix+page('home');
  const rows=destinations.map(([id,label,icon])=>{
    const url=id==='home'?home+'#overview':prefix+page(id);
    const current=id===here?' aria-current="page"':'';
    return '<a class="to-'+id+'" href="'+url+'"'+current+'><svg viewBox="0 0 24 24" aria-hidden="true"><path d="'+icon+'"/></svg>'+label+'</a>';
  });
  const current=here==='home'?' class="on-game"':'';
  return [
    '<!-- Site navigation -->',
    '<div class="destinations'+(compact?' compact':'')+'">',
    '  <button type="button" id="menu" aria-expanded="false" aria-controls="nav" aria-label="Open navigation"><span>Menu</span><i aria-hidden="true"></i></button>',
    '  <'+tag+' id="nav"'+(compact?' role="navigation"':'')+' aria-label="Main">',
    '    <button type="button" id="game-menu"'+current+' aria-controls="game-links" aria-expanded="false">The game</button>',
    '    <div id="game-links">',
    '      '+rows[0],
    '      <div>',
    ...chapters.map(([id,label])=>'        <a href="'+home+'#'+id+'">'+label+'</a>'),
    '      </div>',
    '    </div>',
    ...rows.slice(1).map(row=>'    '+row),
    '  </'+tag+'>',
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
