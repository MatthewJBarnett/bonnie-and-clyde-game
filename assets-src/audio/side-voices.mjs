export function sheetOf(list){return{person:(w,i)=>w,people:Object.fromEntries(list.map(x=>[x.who+'@'+x.id,x.lines]))}}
