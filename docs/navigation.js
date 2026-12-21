(() => {
  'use strict';
  const container=document.querySelector('.destinations');
  const menu=document.getElementById('menu');
  const game=document.getElementById('game-menu');
  const nav=document.getElementById('nav');
  let opened=null;

  function close(returnFocus=false){
    if(!opened)return;
    const button=opened;
    opened=null;
    button.setAttribute('aria-expanded','false');
    menu.setAttribute('aria-label','Open navigation');
    if(returnFocus)button.focus({preventScroll:true});
  }
  for(const button of [menu,game]){
    button.addEventListener('click',()=>{
      if(opened===button)return close(true);
      close();
      opened=button;
      button.setAttribute('aria-expanded','true');
      if(button===menu)menu.setAttribute('aria-label','Close navigation');
      document.getElementById(button.getAttribute('aria-controls')).scrollTop=0;
    });
  }
  nav.addEventListener('click',event=>{
    const link=event.target.closest('a');
    if(!link)return;
    // Keep the current pin or weapon intact when reselecting an open tool.
    if(link.matches('[aria-current=page]:not(.to-home)')&&!event.metaKey&&!event.ctrlKey&&!event.shiftKey){
      event.preventDefault();
      return close(true);
    }
    close();
  });
  function outside(event){
    if(!opened)return;
    const panel=document.getElementById(opened.getAttribute('aria-controls'));
    if(!panel.contains(event.target)&&!opened.contains(event.target))close();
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
  // Keep each tool's own deep link for the lifetime of this tab. Only
  // global destinations resume, so an explicit map, pin or build still wins.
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
  window.addEventListener('hashchange',()=>close());
  const wide=matchMedia('(min-width:921px)');
  wide.addEventListener('change',()=>close());
  // Keep browser tab order in sync with the layout on both sides of the breakpoint.
  const bar=container.closest('.bar');
  if(bar){
    function order(){
      if(wide.matches)bar.insertBefore(container,bar.querySelector('.actions'));
      else bar.append(container);
    }
    wide.addEventListener('change',order);
    order();
  }
})();
