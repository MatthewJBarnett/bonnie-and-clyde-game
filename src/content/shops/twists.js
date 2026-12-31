import {rows} from './_kit.js';
// What makes one hold-up in a shop different from the next. The order is the order in which a crew meets them: the first robbery of a game has none, the second takes the first row that fits its shop,
// and so on, round and round. A row with places belongs to those shops alone and is always there. UBCRobberySubsystem, docs/unreal/economy.md.
// kind   friend  the clerk is glad to give the money and calls nobody
//        box     the till is nearly empty, the money is somewhere else. ask: the clerk says where
//        gun     a shotgun lies under the counter. ask: the clerk steps away from it, and you have it
//        visitor somebody comes in after a few seconds
//        ring    the telephone rings, and the operator listens. ask: the clerk answers it
//        dog     a dog barks behind the shop until the neighbours come. ask: the clerk makes it stop
//        known   the clerk has seen the picture of somebody who wears no mask
// uses   as in uses.js; - for all. say: the clerk. ask: what a player tells the clerk. good, bad: the answer. tell: the line on the screen
export default rows('twist','twist:',['id','kind','places:list','uses:list','say:text','ask:text','good:text','bad:text','tell:text'],`
hen|box|grapevine_store|-|There are only a few dollars in the till. The rest is in the box under Judith, my hen.|Lift the hen off the box!|All right. Move, Judith. Here's the box with the rest of the money.|She pecks everybody but me, and my hands are shaking too much. Give me a moment.|The till was nearly empty. The rest of the money is in a box under the hen.
guns_ring|ring|dallas_guns|-|That's my telephone. If I don't answer, the operator will send somebody to look.|Answer it, and say that everything is all right!|Hello? No, everything's all right here. I'm only busy with customers. Goodbye.|Hello? I... I can't talk now. Please...|The telephone is ringing. Somebody has to answer it.
friend|friend|-|general grocery cafe bakery hardware feed dry barber parts garage|The bank is going to take this shop from me next month. Take the money. I would rather give it to you, and I won't call anybody.|-|-|-|The clerk will not call the police.
visitor|visitor|-|-|Come in, Mrs. Pruitt... No, wait! Don't come in!|-|-|-|A customer is coming to the door. Close it, or be ready.
box|box|-|-|That's all there is in the till. Business is bad.|Where is the rest of the money?|All right! It's in the cigar box, behind the coffee. Here, take it.|There isn't any more. I swear it.|The till was nearly empty, and the clerk keeps looking at a shelf.
gun|gun|-|general grocery hardware feed butcher drugs cafe parts garage guns office|Easy, now. I'm not doing anything. My hands are right here.|Step away from the counter!|All right, all right. There's a shotgun under there. Take it.|I'm not moving. You'll have to come and get me.|The clerk keeps looking under the counter. Keep your gun on the clerk.
ring|ring|-|-|That's the telephone. If I don't answer, the operator will send somebody to look.|Answer it, and say that everything is all right!|Hello? No, everything's all right here. I'm only busy with a customer. Goodbye.|Hello? I... I can't talk now. Please...|The telephone is ringing. Somebody has to answer it.
dog|dog|-|general grocery hardware feed butcher bakery parts garage|That's my dog in the back yard. He barks when he hears strangers, and the neighbours know it.|Make the dog be quiet!|Quiet, Duke! Quiet! ... There. Good dog.|He won't listen to me when I'm scared!|A dog is barking behind the shop. The neighbours will soon come and look.
known|known|-|-|I know you. Your picture was in the newspaper.|-|-|-|The clerk knows your face and will tell the police who you are. Next time, cover your face before you go in.
`);
