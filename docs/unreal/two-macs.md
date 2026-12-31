# Two Macs, one bank
For two people in one house who want to rob the bank together. No programming needed. **Written from the code; two real computers have not tried it yet.** One of you is the **host** (the game runs on that Mac), the other is the **guest**. Forty minutes, the first time an hour.

| | Do this | Then you see |
|---|---|---|
| 1 | Both: join the same Wi-Fi, or plug both into the same router. Not one of you in the guest network. Chargers in, lids open. | the same network name on both Macs |
| 2 | Copy the app from one Mac to the other with AirDrop, and put it into Applications on both. Do not use two apps from different days. | the same app on both |
| 3 | Both: double-click it. If macOS cannot check it: Done, then System Settings, Privacy & Security, scroll down, Open Anyway. Only the first time. | the front page of a newspaper, BONNIE & CLYDE |
| 4 | Host: **New or saved game**, choose **Everybody on this home network**, then **Start a new game**. | Main Street in Grapevine, and the message "Friends on your home network can join now", with an address such as 192.168.1.20. Write it down |
| 5 | Host: macOS may ask about devices on your **local network** and about **incoming connections**: Allow, both times. The question can lie behind the game: look with Command-Tab. | no more questions |
| 6 | Guest: **Join a friend**. Allow the same question here. Wait ten seconds. | the host's game in the list on the right |
| 7 | Guest: click the game in the list. Then choose a character that is still free. | black for a minute at most, then you stand beside the host |
| 8 | Both: stand together. Host: walk to Knuckles Doyle by the store, hold E, take the bank job. | the same task at the top of both screens |
| 9 | Rob the bank. The one who took the job decides the questions; the other can press a number as advice. Both can hold up, empty drawers, carry a sack, drive. Both get into the car, lose the police, go back to Knuckles. | "Your share: $..." on **both** screens, whoever carried the sack |
| 10 | Both: press Esc and look at your money. Guest: **Leave the game**, then join again. Host: Leave the game, then Continue your last game. | the money is still there, for both |

**Please send back:** the number of the first step that went wrong, on which Mac, and the words on the screen. A photo with a phone is fine.

## When something goes wrong
| You see | Do this |
|---|---|
| The list stays empty | Steps 1 and 5 again. System Settings, Privacy & Security, Local Network: the game is switched on, on **both** Macs. Then System Settings, Network, Firewall on the host's Mac: let the game in, or switch the firewall off while you play and on again afterwards |
| Still empty | Guest: type the address from step 4 where the code goes, press Join |
| "This Mac isn't letting the game reach other computers" | The same switch, on this Mac |
| "No game on this network has the code ..." | A letter is wrong, or the host has closed the game. The host finds the code with Esc, Friends and game code |
| "Your friend has a newer version of the game" (or older, or made with another Unreal) | Step 2 again, from the Mac with the newer app |
| "The host is busy. Trying again automatically" | Wait. It goes on by itself |
| "Bad connection to the host" | Wait. Ten seconds are survived |
| "The connection was lost. Trying to reconnect" | Put the cable back, wake the other Mac. Your place is kept for a minute |
| "You are the host now" on the guest's Mac | The host's Mac has gone. The game runs on here with everybody's money, at most about ten seconds older. If the host's Mac is back within four minutes, the guest returns to it by itself, and what was done meanwhile is gone |
| "... now there are two games" | One of you leaves the game and joins the other's |

## Good to know
- The game is saved on the host's Mac, for both. If you leave as a guest, your money and your things stay in that game until you join it again **on the same Mac**.
- The screen of both Macs stays on while you play together. Closing the lid, or Sleep in the Apple menu, still sends a Mac to sleep.
- **The guest may come late:** in the middle of the job they stand near the host and are in it, if the host is close by. Whoever is in the crew at the end is paid.
- **Shot:** the other one can help you up. **Arrested:** the job waits or goes on with the free one, who can pay your fine or open the cell; after at most three minutes you are out.
- **The guest leaves in the middle:** the job goes on. If they were inside the bank during the robbery, their share waits for them.

What a machine has checked: `Scripts/check_next.sh two` plays the same job with two copies on one computer, and says for each whether it was paid.
