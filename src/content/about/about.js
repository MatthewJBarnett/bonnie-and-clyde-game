// The page "About this game" on the title page. One record for each part, shown from top to bottom; a part without text is not shown.
// Facts and licenses: docs/ASSETS.md. Checked by _check.mjs: every font of assets-src/brands/print_fonts is named here.
// `exact`: the words of a license. Do not change or translate them, only the year: it is the year in which this version is given away.
// `people` stays empty until those who worked on the game say that they want to be named, and how.
const part=(id,title,text,more={})=>({id:'about_'+id,part:id,title,text,...more});
export default [
 part('game','About this game',["This is a game about Bonnie Parker and Clyde Barrow, who robbed stores, gas stations and banks between 1932 and 1934. One to six people can play it.","The game is not finished. Some things are missing, and some do not work yet."]),
 part('dead','The dead were real',["Bonnie and Clyde were real, and so were the people who were killed. Many of them were police officers with families. Nothing here is meant to make fun of them or to praise the killings."]),
 part('invented','What is invented',["Most conversations, townspeople and side jobs are invented, and the victims have other names.","At the end of the game you can read what really happened."]),
 part('engine','Unreal Engine',["Bonnie and Clyde uses Unreal® Engine. Unreal® is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere.","Unreal® Engine, Copyright 1998 – 2027, Epic Games, Inc. All rights reserved."],{exact:true}),
 part('bodies','Bodies and faces',["The people in the game were shaped from the base body of MakeHuman (makehumancommunity.org), which its makers gave to everybody under CC0 1.0. Clothes, hair and the finished faces are our own work. No face was copied from a photograph."]),
 part('voices','Voices',["The recorded voices were made with ElevenLabs (elevenlabs.io), from the voices in its library. None of them imitates a real person."]),
 part('fonts','Lettering on posters and labels',["Posters, labels and small print use these fonts, which are free under the SIL Open Font License 1.1 (openfontlicense.org):"],{names:['Abril Fatface','Alfa Slab One','Anton','Bevan','Big Shoulders','Bowlby One','Cabin Sketch','Caveat Brush','Chango','Cinzel','Covered By Your Grace','Crimson Pro','Erica One','Federo','Fredericka the Great','Gloock','Goudy Bookletter 1911','Gravitas One','Holtwood One SC','Homemade Apple','IM Fell Double Pica','IM Fell English','IM Fell Great Primer SC','Kaushan Script','League Gothic','Leckerli One','Lilita One','Limelight','Nothing You Could Do','Old Standard TT','Oleo Script','Pinyon Script','Poiret One','Reenie Beanie','Rock Salt','Rye','Sancreek','Six Caps','Sorts Mill Goudy','Special Elite','Stardos Stencil','Ultra','UnifrakturCook','UnifrakturMaguntia','Yesteryear']}),
 part('ours','Everything else',["Models, pictures, sounds and all other texts were made for this game."]),
 part('people','Made by',[]),
];
