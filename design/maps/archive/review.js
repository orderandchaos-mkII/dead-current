// Local-only survey source. The shared renderer defaults to the small
// public edition whenever this module is absent.
'use strict'
window.FieldHistory=(()=>{
  const folder='../../captures/local/streets/edition/'
  const path=(part,id)=>folder+part+'/'+id+'.webp'
  const current=tag=>/^(?:[KSYBM]N\d{3}|[YBM]-[a-z]+\d*(?:-night)?)$/.test(tag)?'views/'+tag+'.webp':path('current',tag)
  const old=new Set(Takes.old),before=new Set(Takes.before)
  const figure=(label,url)=>`<figure><img alt="${label}" src="${url}"><figcaption>${label}</figcaption></figure>`
  return {
    still:current,inside:id=>path('ink',id+'-in'),study:id=>path('ink',id),
    data:name=>/^data-[YBM]\.js$/.test(name)?name:'../../design/maps/archive/'+name,
    frames(tag){
      const list={}
      if(before.has(tag))list.first=['Before detail',path('first',tag)]
      if(old.has(tag))list.old=['Pre-resize',path('old',tag)]
      return list
    },
    compare:tag=>before.has(tag)?figure('Before detail',path('first',tag))+figure('Current',current(tag)):null
  }
})()
