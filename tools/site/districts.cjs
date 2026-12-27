// Public plates share their stable IDs and survey bounds with extent.hpp
// and map-sheet.hpp. Display order is independent of the protocol slot.
'use strict'
const districts={
  H:{id:3,slug:'highcross',name:'Highcross',scale:2.125},
  P:{id:4,slug:'blackpine',name:'Blackpine Works',scale:2.25}
}
const keys=Object.keys(districts)
module.exports={districts,keys}
