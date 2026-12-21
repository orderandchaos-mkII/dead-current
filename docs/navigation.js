(() => {
  'use strict';
  const bar=document.querySelector('.site-bar');
  const menu=document.getElementById('menu');
  const nav=document.getElementById('nav');
  const sections=document.getElementById('sections');
  const wide=matchMedia('(min-width:921px)');
  let opened=null;
  const panel=button=>document.getElementById(button.getAttribute('aria-controls'));
  function close(returnFocus=false){
    if(!opened)return;
    const button=opened;
    opened=null;
    button.setAttribute('aria-expanded','false');
    menu.setAttribute('aria-label','Open navigation');
    if(returnFocus)button.focus({preventScroll:true});
  }
  for(const button of [menu,sections].filter(Boolean)){
    button.addEventListener('click',()=>{
      if(opened===button)return close(true);
      close();
      opened=button;
      button.setAttribute('aria-expanded','true');
      if(button===menu)menu.setAttribute('aria-label','Close navigation');
      panel(button).scrollTop=0;
    });
    panel(button).addEventListener('click',event=>{
      const link=event.target.closest('a');
      if(!link)return;
      // Keep the current pin or weapon intact when reselecting an open tool.
      if(link.matches('[aria-current=page]:is(.to-atlas,.to-armoury)')&&!event.metaKey&&!event.ctrlKey&&!event.shiftKey){
        event.preventDefault();
        return close(true);
      }
      close();
    });
  }
  function outside(event){
    if(opened&&!panel(opened).contains(event.target)&&!opened.contains(event.target))close();
  }
  document.addEventListener('pointerdown',outside);
  document.addEventListener('focusin',outside);
  document.addEventListener('keydown',event=>{
    if(opened&&event.key==='Escape'){
      event.preventDefault();
      event.stopPropagation();
      close(true);
    }
  },true);
  window.addEventListener('hashchange',()=>close());

  // Put the mobile menu last in both the visual and keyboard order.
  const destinations=menu.parentElement;
  const play=bar.querySelector('.to-play');
  function order(){
    close();
    if(wide.matches)bar.insertBefore(destinations,play);
    else bar.append(destinations);
  }
  wide.addEventListener('change',order);
  order();

  // Only the global links resume a tool. Explicit district, pin and build
  // links always take precedence, and the state belongs to this tab alone.
  const tools=[
    [nav.querySelector('.to-atlas'),'dc.nav.atlas',/^#(?:map|props|topology|turntables)(?:[?]|$)/],
    [nav.querySelector('.to-armoury'),'dc.nav.armoury',/^#v1[.]/]
  ];
  window.addEventListener('pagehide',()=>{
    close();
    for(const [link,key,valid] of tools){
      if(!link.hasAttribute('aria-current')||!valid.test(location.hash))continue;
      try{sessionStorage.setItem(key,location.hash);}catch{}
    }
  });
  window.addEventListener('pageshow',()=>{
    for(const [link,key,valid] of tools){
      if(link.hasAttribute('aria-current'))continue;
      try{
        const fragment=sessionStorage.getItem(key);
        if(valid.test(fragment))link.hash=fragment;
      }catch{}
    }
  });

  // Mark the section passing under the sticky header without filling browser
  // history with scroll positions. The final section may be shorter than a screen.
  const local=document.querySelector('[data-sections]');
  if(!local)return;
  const links=[...local.querySelectorAll('a')];
  const targets=links.map(link=>document.getElementById(link.hash.slice(1)));
  const header=document.getElementById('top');
  let pending=false,active=-1;
  function mark(){
    pending=false;
    const line=header.getBoundingClientRect().bottom+Math.min(120,innerHeight*.16);
    const bottom=scrollY+innerHeight>=document.documentElement.scrollHeight-2;
    let index=bottom?links.length-1:targets.findLastIndex(el=>el.getBoundingClientRect().top<=line);
    if(index<0)index=0;
    if(index===active)return;
    active=index;
    for(const [i,link] of links.entries()){
      if(i===index)link.setAttribute('aria-current','location');
      else link.removeAttribute('aria-current');
    }
    if(sections)sections.querySelector('span').textContent=links[index].textContent;
  }
  function schedule(){
    if(!pending)requestAnimationFrame(mark);
    pending=true;
  }
  window.addEventListener('scroll',schedule,{passive:true});
  window.addEventListener('resize',schedule);
  window.addEventListener('pageshow',schedule);
  new ResizeObserver(schedule).observe(document.body);
  mark();
})();
