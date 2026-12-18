// Address-level choices, independent of the order in which a district bakes.
// Only the occupied face of a shuttered block gets a business. Window and
// service patterns belong to the property, so changing tenants preserves them.
'use strict'
const assert=require('node:assert/strict')

// Bracket, tube pictogram, primary lamp, trim, canopy. Two shops with the
// same trade can use different installations (see the per-lot overrides).
const tenants={
  BAIT:    ['drum','fish','mint','rose','scallop'],
  ICE:     ['blade','frost','blue','mint','rail'],
  MARKET:  ['wing','basket','rose','gold','scallop'],
  PHOTOS:  ['box','camera','blue','rose','step'],
  NEWS:    ['blade','flash','gold','blue','rail'],
  TAXI:    ['wing','checker','gold','rose','step'],
  FLORIST: ['drum','flower','rose','mint','scallop'],
  FOOD:    ['box','bowl','mint','gold','rail'],
  BAR:     ['kite','glass','rose','blue','step'],
  VIDEO:   ['box','tape','blue','rose','step'],
  TICKETS: ['wing','ferry','mint','blue','rail'],
  BEDS:    ['drum','moon','blue','gold','scallop'],
  CABS:    ['kite','checker','gold','mint','rail'],
  HOSTEL:  ['blade','key','rose','mint','step'],
  GAMES:   ['box','stick','mint','rose','step'],
  BREAD:   ['drum','wheat','gold','rose','scallop'],
  CLUB:    ['kite','pulse','blue','rose','step'],
  STEREO:  ['wing','wave','mint','blue','step'],
  CASH:    ['blade','star','rose','gold','rail'],
  OPTICS:  ['drum','eye','mint','rose','step'],
  FOTO:    ['kite','camera','gold','blue','scallop'],
  FAX:     ['blade','flash','blue','mint','rail'],
  LOANS:   ['wing','star','rose','blue','rail'],
  PAGER:   ['box','wave','mint','gold','step'],
  CLINIC:  ['drum','cross','mint','rose','rail'],
  TAPES:   ['box','tape','rose','mint','step'],
  TOOLS:   ['kite','bolt','gold','blue','rail'],
  MOTORS:  ['wing','bolt','blue','rose','step'],
  RITES:   ['blade','star','rose','gold','rail'],
  CAFE:    ['drum','cup','gold','mint','scallop'],
  BOOKS:   ['box','book','mint','gold','scallop'],
  BATHS:   ['kite','steam','blue','mint','rail'],
  ARCADE:  ['blade','stick','rose','blue','step'],
  SPORT:   ['wing','star','mint','rose','rail'],
  FILM:    ['kite','camera','gold','rose','scallop'],
  DISCO:   ['drum','disc','rose','mint','step'],
  RECORDS: ['blade','disc','blue','gold','rail'],
  VHS:     ['box','tape','mint','rose','step'],
  RADIO:   ['kite','wave','rose','blue','rail'],
  COLOUR:  ['wing','flash','blue','rose','step'],
  MOTEL:   ['blade','key','gold','rose','rail'],
  PAWN:    ['drum','key','mint','blue','scallop'],
  CHIPS:   ['kite','fish','gold','mint','scallop'],
  MUSIC:   ['blade','wave','mint','rose','step']
}
const sockets={
  mount:['blade','drum','kite','box','wing'],
  mark:[...new Set(Object.values(tenants).map(t=>t[1]))],
  tube:['blue','rose','mint','gold'],
  canopy:['scallop','step','rail'],
  windows:['sash','venetian','factory','fanlight','locker','louvre'],
  cabinet:['meter','fuses','breaker','cooler','phones','isolator'],
  feed:['loop','trunk','pair','riser'],
  gate:['slats','fold','mesh','ribbed'],
  paint:['stock','olive','oxide','lagoon','chalk','mulberry'],
  hand:[-1,1]
}
sockets.trim=sockets.tube

// Slot-specific salt keeps the choice of windows independent of the choice
// of paint. Never use the raid RNG here. Navigation and atlas must agree.
function pick(id,slot,options=sockets[slot]){
  let hash=2166136261
  for(const ch of id+'/'+slot)hash=Math.imul(hash^ch.charCodeAt(0),16777619)
  // Mix the low bits too. Most clips have two or four alternatives.
  hash=Math.imul(hash^(hash>>>16),0x7feb352d)
  hash=Math.imul(hash^(hash>>>15),0x846ca68b)
  return options[((hash^(hash>>>16))>>>0)%options.length]
}
function kit(p,override={}){
  const {id,form,sign}=p
  const shop=form==='tenement'||form==='parade'
  const home=shop||form==='court'||form==='tally'
  const rural=['barn','net','salt'].includes(form)
  const settings={
    windows:pick(id,'windows',home?['sash','fanlight','venetian','factory']:['factory','locker','louvre']),
    cabinet:pick(id,'cabinet',form==='exchange'?['breaker','isolator','fuses']:
      rural?['fuses','breaker','meter']:shop?['phones','meter','cooler','fuses']:sockets.cabinet),
    feed:pick(id,'feed',rural?['loop','riser']:sockets.feed),
    paint:pick(id,'paint',rural?['olive','stock','oxide']:['stock','stock',...sockets.paint]),
    hand:pick(id,'hand'),
    gate:pick(id,'gate',shop?['mesh','slats','fold']:rural?['fold','ribbed']:['ribbed','fold','slats'])
  }
  if(shop){
    assert.ok(/^[A-Z0-9 ]{2,10}$/.test(sign||''),id+' needs a short sign')
    const [mount,mark,tube,trim,canopy]=tenants[sign]||[]
    Object.assign(settings,{mount,mark,tube,trim,canopy})
  }else assert.ok(!sign,id+' has no shop front')
  for(const slot of Object.keys(override)){
    assert.ok(Object.hasOwn(settings,slot),id+' cannot mount '+slot)
    settings[slot]=override[slot]
  }
  for(const [slot,value] of Object.entries(settings))
    assert.ok(sockets[slot].includes(value),id+' has invalid '+slot+' ('+value+')')
  if(shop)assert.notEqual(settings.trim,settings.tube,id+' needs a contrasting trim')
  return settings
}
module.exports={kit,tenants,sockets}
