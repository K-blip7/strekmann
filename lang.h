#pragma once
#include <string>
#include <wchar.h>
// Everything he says and everything in the menu and the windows, in Norwegian, English and German.
// The Norwegian text is written where it is used, inside tr(); the other two are looked up here.
// %1 and %2 are filled in by the program. The animals speak the language of the country, too.
enum { NO, EN, DE, LANGS };
static int lang = NO;
struct Word { const wchar_t *no, *en, *de; };
static const Word words[] = {
    // the menu
    {L"Gjør noe nå", L"Do something now", L"Jetzt etwas machen"}, {L"Finn på noe", L"Surprise me", L"Überrasch mich"},
    {L"Pause (gjem ham)", L"Pause (hide him)", L"Pause (verstecken)"}, {L"Hvor aktiv han er", L"How active he is", L"Wie aktiv er ist"},
    {L"Innstillinger…", L"Settings…", L"Einstellungen…"}, {L"Avslutt", L"Quit", L"Beenden"}, {L"Strekmann (pause)", L"Strekmann (paused)", L"Strekmann (Pause)"},
    {L"Lek og sport", L"Play and sports", L"Spiel und Sport"}, {L"Lag mat", L"Cook and bake", L"Kochen und backen"}, {L"På tur", L"Out and about", L"Unterwegs"},
    {L"Dans og show", L"Dance and show", L"Tanz und Show"}, {L"Rolige ting", L"Quiet things", L"Ruhige Sachen"}, {L"Tegn på tavla", L"Draw on the board", L"An die Tafel malen"},
    {L"Jag musa", L"Chase the mouse", L"Die Maus jagen"}, {L"Sprett med ball", L"Bounce a ball", L"Ball spielen"}, {L"Løp", L"Run", L"Rennen"}, {L"Hopp", L"Jump", L"Hüpfen"}, {L"Hopp tau", L"Skip rope", L"Seilspringen"},
    {L"Syng", L"Sing", L"Singen"}, {L"Stek pannekaker", L"Make pancakes", L"Pfannkuchen machen"}, {L"Bak brød", L"Bake bread", L"Brot backen"}, {L"Lag en festkake", L"Make a party cake", L"Eine Torte backen"},
    {L"Jobb på datamaskinen", L"Work on the computer", L"Am Computer arbeiten"}, {L"Les en bok", L"Read a book", L"Ein Buch lesen"}, {L"Fly med ballonger", L"Fly with balloons", L"Mit Ballons fliegen"},
    {L"Kjør bil", L"Drive a car", L"Auto fahren"}, {L"Gå på ski", L"Go skiing", L"Ski fahren"}, {L"Kjør snowboard", L"Go snowboarding", L"Snowboard fahren"}, {L"Tryll", L"Do magic", L"Zaubern"},
    {L"Kast papirfly", L"Throw a paper plane", L"Papierflieger werfen"}, {L"Ta en lur", L"Take a nap", L"Ein Nickerchen machen"},
    {L"Gris", L"Pig", L"Schwein"}, {L"Elefant", L"Elephant", L"Elefant"}, {L"Hund", L"Dog", L"Hund"}, {L"Høne", L"Hen", L"Huhn"}, {L"Katt", L"Cat", L"Katze"}, {L"Edderkopp", L"Spider", L"Spinne"},
    {L"Slange", L"Snake", L"Schlange"}, {L"Frosk", L"Frog", L"Frosch"}, {L"Dør", L"Door", L"Tür"}, {L"Romskip", L"Spaceship", L"Raumschiff"}, {L"Regnsky", L"Rain cloud", L"Regenwolke"}, {L"Fotball", L"Football", L"Fußball"},
    {L"Seg selv", L"Himself", L"Sich selbst"}, {L"Noe som blir feil", L"Something that goes wrong", L"Etwas, das schiefgeht"}, {L"Virvel", L"Swirl", L"Strudel"},
    {L"Dans disco", L"Dance disco", L"Disco tanzen"}, {L"Dans twist", L"Dance the twist", L"Twist tanzen"}, {L"Dans cancan", L"Dance the cancan", L"Cancan tanzen"}, {L"Dans robot", L"Dance the robot", L"Roboter tanzen"},
    {L"Dans halling", L"Dance the halling", L"Halling tanzen"}, {L"Dans macarena", L"Dance the macarena", L"Macarena tanzen"},
    {L"Stille", L"Still", L"Still"}, {L"Rolig", L"Calm", L"Ruhig"}, {L"Middels", L"Medium", L"Mittel"}, {L"Aktiv", L"Active", L"Aktiv"}, {L"Svært aktiv", L"Very active", L"Sehr aktiv"},
    // the settings
    {L"Strekmann – innstillinger", L"Strekmann – settings", L"Strekmann – Einstellungen"}, {L"Utseende", L"Looks", L"Aussehen"}, {L"Oppførsel", L"Behaviour", L"Verhalten"}, {L"Generelt", L"General", L"Allgemein"},
    {L"Farge", L"Colour", L"Farbe"}, {L"Svart", L"Black", L"Schwarz"}, {L"Hvit", L"White", L"Weiß"}, {L"Rød", L"Red", L"Rot"}, {L"Oransje", L"Orange", L"Orange"}, {L"Gul", L"Yellow", L"Gelb"}, {L"Grønn", L"Green", L"Grün"},
    {L"Blå", L"Blue", L"Blau"}, {L"Lilla", L"Purple", L"Lila"}, {L"Rosa", L"Pink", L"Rosa"}, {L"Egen farge", L"Own colour", L"Eigene Farbe"}, {L"Egen farge…", L"Own colour…", L"Eigene Farbe…"},
    {L"Størrelse", L"Size", L"Größe"}, {L"Liten", L"Small", L"Klein"}, {L"Stor", L"Large", L"Groß"},
    {L"Nisselue", L"Santa hat", L"Weihnachtsmütze"}, {L"I desember", L"In December", L"Im Dezember"}, {L"Alltid", L"Always", L"Immer"}, {L"Aldri", L"Never", L"Nie"},
    {L"Sitter, leser og sover", L"Sits, reads and sleeps", L"Sitzt, liest und schläft"}, {L"Finner på noe hvert 10. minutt", L"Something new every 10 min", L"Alle 10 Minuten etwas Neues"},
    {L"Hvert 5. minutt", L"Every 5 minutes", L"Alle 5 Minuten"}, {L"Hvert 1,5 minutt", L"Every 1.5 minutes", L"Alle 1,5 Minuten"}, {L"Hvert halve minutt", L"Every half minute", L"Jede halbe Minute"},
    {L"Hvor lett han faller", L"How easily he falls", L"Wie leicht er fällt"}, {L"Lett", L"Easily", L"Leicht"}, {L"Normalt", L"Normally", L"Normal"}, {L"Holder seg godt fast", L"Holds on tight", L"Hält sich gut fest"},
    {L"Annet", L"Other", L"Sonstiges"}, {L"Prøver å fange musa", L"Tries to catch the mouse", L"Versucht, die Maus zu fangen"},
    {L"Prøver å fange musa (ikke på Stille)", L"Tries to catch the mouse (not when Still)", L"Versucht, die Maus zu fangen (nicht bei Still)"}, {L"Rediger snakkebobler…", L"Edit speech bubbles…", L"Sprechblasen ändern…"},
    {L"Språk", L"Language", L"Sprache"}, {L"Automatisk", L"Automatic", L"Automatisch"}, {L"Oppstart", L"Startup", L"Start"}, {L"Start med Windows", L"Start with Windows", L"Mit Windows starten"},
    {L"Hurtigtaster", L"Hotkeys", L"Tastenkürzel"}, {L"Pause", L"Pause", L"Pause"}, {L"Ingen", L"None", L"Keine"},
    {L"Den hurtigtasten skriver et tegn på tastaturet ditt. Velg en annen.", L"That hotkey types a character on your keyboard. Please choose another one.", L"Dieses Tastenkürzel schreibt auf deiner Tastatur ein Zeichen. Bitte wähle ein anderes."},
    {L"Den hurtigtasten er allerede i bruk av et annet program. Velg en annen.", L"That hotkey is already used by another program. Please choose another one.", L"Dieses Tastenkürzel wird schon von einem anderen Programm benutzt. Bitte wähle ein anderes."},
    {L"Oppdatering", L"Updates", L"Updates"}, {L"Oppdater automatisk", L"Update automatically", L"Automatisch aktualisieren"}, {L"Se etter ny versjon", L"Check for updates", L"Nach Updates suchen"},
    {L"Du har versjon %1", L"You have version %1", L"Du hast Version %1"}, {L"Versjon %1 er klar", L"Version %1 is ready", L"Version %1 ist da"},
    {L"Hjelp", L"Help", L"Hilfe"}, {L"Vis velkomsten", L"Show the welcome", L"Begrüßung zeigen"}, {L"Lukk", L"Close", L"Schließen"},
    {L"Ctrl+Alt+Q", L"Ctrl+Alt+Q", L"Strg+Alt+Q"}, {L"Ctrl+Alt+X", L"Ctrl+Alt+X", L"Strg+Alt+X"}, {L"Ctrl+Alt+F12", L"Ctrl+Alt+F12", L"Strg+Alt+F12"}, {L"Ctrl+Alt+S", L"Ctrl+Alt+S", L"Strg+Alt+S"}, {L"Ctrl+Alt+D", L"Ctrl+Alt+D", L"Strg+Alt+D"}, {L"Ctrl+Alt+F11", L"Ctrl+Alt+F11", L"Strg+Alt+F11"}, {L"Ctrl+Alt+P", L"Ctrl+Alt+P", L"Strg+Alt+P"}, {L"Ctrl+Alt+H", L"Ctrl+Alt+H", L"Strg+Alt+H"}, {L"Ctrl+Alt+F10", L"Ctrl+Alt+F10", L"Strg+Alt+F10"},
    // new versions and messages
    {L"Laster ned versjon %1…", L"Downloading version %1…", L"Version %1 wird geladen…"}, {L"★ Oppdater til versjon %1 og start på nytt", L"★ Update to version %1 and restart", L"★ Auf Version %1 aktualisieren und neu starten"},
    {L"Strekmann fikk ikke oppdatert seg selv. Den gamle versjonen virker som før.", L"Strekmann could not update himself. The old version works as before.", L"Strekmann konnte sich nicht aktualisieren. Die alte Version funktioniert wie bisher."},
    {L"Vil du åpne nedlastingssiden i stedet?", L"Do you want to open the download page instead?", L"Möchtest du stattdessen die Download-Seite öffnen?"}, {L"feil %1", L"error %1", L"Fehler %1"},
    {L"Nedlastingen ble stoppet", L"The download was stopped", L"Der Download wurde gestoppt"}, {L"Den nye versjonen er ikke klar på nettet ennå", L"The new version is not ready online yet", L"Die neue Version ist noch nicht online"},
    {L"Får ikke lagre den nye fila i mappa", L"Cannot save the new file in the folder", L"Die neue Datei lässt sich nicht speichern"}, {L"Får ikke byttet ut fila", L"Cannot replace the file", L"Die Datei lässt sich nicht ersetzen"}, {L"Windows stoppet den nye versjonen", L"Windows stopped the new version", L"Windows hat die neue Version gestoppt"},
    {L"Prøv igjen om noen minutter.", L"Try again in a few minutes.", L"Versuch es in ein paar Minuten noch einmal."}, {L"Kanskje et antivirusprogram eller nettverket stopper den.", L"Perhaps an antivirus program or the network is stopping it.", L"Vielleicht blockiert ein Virenschutz oder das Netzwerk die Datei."},
    {L"Fikk ikke sjekket om det finnes en ny versjon. Er du på nett?", L"Could not check for a new version. Are you online?", L"Es ließ sich nicht prüfen, ob es eine neue Version gibt. Bist du online?"},
    {L"Du har den nyeste versjonen (%1).", L"You have the latest version (%1).", L"Du hast die neueste Version (%1)."},
    {L"Versjon %1 er klar. Du har %2.\n\nVil du oppdatere og starte Strekmann på nytt?", L"Version %1 is ready. You have %2.\n\nDo you want to update and restart Strekmann?", L"Version %1 ist da. Du hast %2.\n\nMöchtest du aktualisieren und Strekmann neu starten?"},
    {L"Strekmann kjører allerede. Du finner ikonet ved klokka, kanskje bak den lille pilen (^).", L"Strekmann is already running. His icon is next to the clock, maybe behind the small arrow (^).", L"Strekmann läuft schon. Das Symbol ist neben der Uhr, vielleicht hinter dem kleinen Pfeil (^)."},
    // the window where his lines are edited
    {L"Rediger snakkebobler", L"Edit speech bubbles", L"Sprechblasen ändern"}, {L"Hva sier han når han gjør dette?", L"What does he say when he does this?", L"Was sagt er, wenn er das macht?"},
    {L"Skriv én tekst per linje. Han velger en tilfeldig hver gang. Er feltet tomt, brukes standardtekstene.", L"Write one text per line. He picks one at random each time. If the box is empty, he uses the standard texts.", L"Schreib einen Text pro Zeile. Er wählt jedes Mal zufällig einen aus. Ist das Feld leer, nimmt er die Standardtexte."},
    {L"Prøv nå", L"Try now", L"Testen"}, {L"Tilbakestill til standard", L"Reset to standard", L"Auf Standard zurücksetzen"}, {L"Lagre", L"Save", L"Speichern"}, {L"Avbryt", L"Cancel", L"Abbrechen"}, {L"Fikk ikke lagret tekstene.", L"Could not save the texts.", L"Die Texte konnten nicht gespeichert werden."},
    {L"Ballonger", L"Balloons", L"Ballons"}, {L"Bil", L"Car", L"Auto"}, {L"Ski", L"Skiing", L"Ski"}, {L"Snowboard", L"Snowboard", L"Snowboard"}, {L"Trylling", L"Magic", L"Zaubern"}, {L"Støt", L"Electric shock", L"Stromschlag"}, {L"Tavle", L"Board", L"Tafel"}, {L"Tavle: dyret våkner", L"Board: the animal wakes up", L"Tafel: das Tier erwacht"},
    // the welcome
    {L"Hei! Jeg bor her nå.", L"Hi! I live here now.", L"Hallo! Ich wohne jetzt hier."}, {L"Klikk på ikonet mitt ved klokka hvis du vil endre noe.", L"Click my icon next to the clock if you want to change something.", L"Klick auf mein Symbol neben der Uhr, wenn du etwas ändern willst."},
    {L"Trykk %1, så finner jeg på noe!", L"Press %1 and I'll come up with something!", L"Drück %1, dann fällt mir etwas ein!"}, {L"Velg «Gjør noe nå» i menyen, så finner jeg på noe!", L"Choose “Do something now” in the menu and I'll come up with something!", L"Wähle „Jetzt etwas machen“ im Menü, dann fällt mir etwas ein!"},
    // about
    {L"Om Strekmann", L"About Strekmann", L"Über Strekmann"}, {L"Om Strekmann…", L"About…", L"Über…"},
    {L"En liten strekmann som bor på skjermen din. Han går på vinduene, klatrer, danser og finner på ting. Han er gratis, og han sender ingen opplysninger om deg.", L"A little stick man who lives on your screen. He walks on your windows, climbs, dances and comes up with things. He is free, and he sends no information about you.", L"Ein kleines Strichmännchen, das auf deinem Bildschirm wohnt. Es läuft auf den Fenstern, klettert, tanzt und lässt sich etwas einfallen. Es ist kostenlos und sendet keine Informationen über dich."},
    {L"Les mer", L"Read more", L"Mehr erfahren"}, {L"Åpner bruksanvisningen på GitHub", L"Opens the instructions on GitHub", L"Öffnet die Anleitung auf GitHub"},
    {L"Meld fra om feil eller gi tilbakemelding", L"Report a problem or give feedback", L"Fehler melden oder Feedback geben"}, {L"Åpner et skjema på GitHub. Du trenger en gratis konto der, og alle kan lese det du skriver", L"Opens a form on GitHub. You need a free account there, and everyone can read what you write", L"Öffnet ein Formular auf GitHub. Du brauchst dort ein kostenloses Konto, und alle können deinen Text lesen"},
    {L"Vis loggen", L"Show the log", L"Protokoll anzeigen"}, {L"Viser når han startet og hvorfor han stoppet", L"Shows when he started and why he stopped", L"Zeigt, wann er gestartet ist und warum er aufgehört hat"},
    {L"Hva skjedde, eller hva ønsker du deg?", L"What happened, or what would you like?", L"Was ist passiert, oder was wünschst du dir?"},
    // the shock when the charger is plugged in
    {L"Få støt", L"Get a shock", L"Einen Schlag bekommen"}, {L"Får støt når laderen settes inn", L"Gets a shock when you plug in the charger", L"Bekommt einen Schlag beim Einstecken"},
    {L"Au! Det merket jeg!", L"Ouch! I felt that!", L"Au! Das hab ich gespürt!"}, {L"Hvem satte inn den?!", L"Who plugged that in?!", L"Wer hat das eingesteckt?!"}, {L"Rumpa mi er 100 % ladet!", L"My bum is 100% charged!", L"Mein Po ist zu 100 % geladen!"},
    {L"Du kunne ha advart meg!", L"You could have warned me!", L"Du hättest mich warnen können!"}, {L"Nå er jeg helt våken!", L"Now I'm wide awake!", L"Jetzt bin ich hellwach!"}, {L"Det lukter svidd …", L"Something smells burnt …", L"Hier riecht es verbrannt …"},
    {L"Klatre på et vindu", L"Climb a window", L"Auf ein Fenster klettern"}, {L"Her er det ingenting å klatre på!", L"There is nothing to climb here!", L"Hier gibt es nichts zum Klettern!"},
    // the modes
    {L"Modus", L"Mode", L"Modus"}, {L"Alltid her", L"Always here", L"Immer da"}, {L"På besøk", L"Visiting", L"Zu Besuch"}, {L"Pomodoro", L"Pomodoro", L"Pomodoro"},
    {L"På skjermen hele tiden", L"On the screen all the time", L"Ist die ganze Zeit da"}, {L"Kommer innom av og til", L"Drops by now and then", L"Kommt ab und zu vorbei"}, {L"Borte når du jobber", L"Away while you work", L"Weg, wenn du arbeitest"},
    {L"Kommer innom", L"Drops by", L"Kommt vorbei"}, {L"Jobb", L"Work", L"Arbeit"}, {L"Kort pause", L"Short break", L"Kurze Pause"}, {L"Lang pause", L"Long break", L"Lange Pause"}, {L"%1 min", L"%1 min", L"%1 Min."}, {L"ca. hvert %1. minutt", L"about every %1 min", L"etwa alle %1 Min."},
    {L"Den lange pausen kommer etter fire runder.", L"The long break comes after four rounds.", L"Die lange Pause kommt nach vier Runden."},
    {L"Strekmann er ute på tur", L"Strekmann is out for a walk", L"Strekmann ist unterwegs"}, {L"Jobb: %1 min igjen (runde %2 av 4)", L"Work: %1 min left (round %2 of 4)", L"Arbeit: noch %1 Min. (Runde %2 von 4)"}, {L"Pause: %1 min igjen", L"Break: %1 min left", L"Pause: noch %1 Min."},
    {L"Nå blir jeg her!", L"I'm staying now!", L"Jetzt bleibe ich hier!"}, {L"Ha det! Jeg kommer innom av og til.", L"Bye! I'll drop by now and then.", L"Tschüss! Ich komme ab und zu vorbei."}, {L"Lykke til! Vi ses i pausen.", L"Good luck! See you in the break.", L"Viel Erfolg! Wir sehen uns in der Pause."},
    {L"Hei hei!", L"Hi there!", L"Hallöchen!"}, {L"Savnet du meg?", L"Did you miss me?", L"Hast du mich vermisst?"}, {L"Jeg var i nabolaget!", L"I was in the neighbourhood!", L"Ich war gerade in der Nähe!"}, {L"Bare en liten tur innom!", L"Just popping in!", L"Ich schau nur kurz vorbei!"},
    {L"Ha det! Vi ses!", L"Bye! See you!", L"Tschüss! Bis bald!"}, {L"Nå må jeg videre!", L"Time for me to go!", L"Ich muss weiter!"}, {L"Ha det bra så lenge!", L"Take care until next time!", L"Mach's gut so lange!"}, {L"Lykke til videre!", L"Good luck with the rest!", L"Viel Erfolg weiterhin!"},
    {L"Tilbake til jobb!", L"Back to work!", L"Zurück an die Arbeit!"}, {L"Pausen er over. Lykke til!", L"The break is over. Good luck!", L"Die Pause ist vorbei. Viel Erfolg!"}, {L"Pause! Strekk på deg!", L"Break! Have a stretch!", L"Pause! Streck dich mal!"}, {L"Pause! Hent deg noe å drikke!", L"Break! Get yourself a drink!", L"Pause! Hol dir was zu trinken!"},
    {L"Bra jobbet! Nå tar vi pause.", L"Well done! Time for a break.", L"Gut gemacht! Jetzt ist Pause."}, {L"Fire runder! Nå blir det kake!", L"Four rounds! Time for cake!", L"Vier Runden! Jetzt gibt's Kuchen!"},
    // what he says
    {L"Hurra, jeg flyr!", L"Woohoo, I'm flying!", L"Hurra, ich fliege!"}, {L"Hei der nede!", L"Hello down there!", L"Hallo da unten!"}, {L"For en utsikt!", L"What a view!", L"Was für eine Aussicht!"}, {L"Høyere, høyere!", L"Higher, higher!", L"Höher, höher!"}, {L"Dette er livet!", L"This is the life!", L"So lässt es sich leben!"},
    {L"Tut tut!", L"Beep beep!", L"Tut tut!"}, {L"Hvem vil sitte på?", L"Who wants a ride?", L"Wer will mitfahren?"}, {L"Snart framme!", L"Nearly there!", L"Gleich da!"}, {L"Jeg har nesten lappen!", L"I almost have a licence!", L"Ich hab fast den Führerschein!"}, {L"Fin dag for en kjøretur!", L"Lovely day for a drive!", L"Schöner Tag für eine Spritztour!"},
    {L"Heia Norge!", L"Snow at last!", L"Endlich Schnee!"}, {L"Ut på tur, aldri sur!", L"Fresh air, happy me!", L"Frische Luft, gute Laune!"}, {L"Har noen husket kvikklunsj?", L"Did anyone bring chocolate?", L"Hat jemand Schokolade dabei?"}, {L"Så du det hoppet?", L"Did you see that jump?", L"Hast du den Sprung gesehen?"}, {L"Perfekt føre i dag!", L"Perfect snow today!", L"Perfekter Schnee heute!"},
    {L"Se på dette trikset!", L"Watch this trick!", L"Schau dir den Trick an!"}, {L"Ny personlig rekord!", L"New personal best!", L"Neuer persönlicher Rekord!"}, {L"Jeg lander alltid! Nesten.", L"I always land it! Almost.", L"Ich lande immer! Fast immer."}, {L"Wohoo!", L"Woohoo!", L"Juhu!"}, {L"Hvem trenger skiheis?", L"Who needs a ski lift?", L"Wer braucht schon einen Skilift?"},
    {L"Abrakadabra!", L"Abracadabra!", L"Abrakadabra!"}, {L"Simsalabim!", L"Hocus pocus!", L"Simsalabim!"}, {L"Ta-da!", L"Ta-da!", L"Tada!"}, {L"Hvor kom den fra?", L"Where did that come from?", L"Wo kommt der denn her?"}, {L"Ingenting i ermene!", L"Nothing up my sleeves!", L"Nichts im Ärmel!"},
    {L"Nå skal du få se!", L"Just you watch!", L"Jetzt pass mal auf!"}, {L"Jeg er en stor kunstner!", L"I'm a great artist!", L"Ich bin ein großer Künstler!"}, {L"Hva skal jeg tegne i dag?", L"What shall I draw today?", L"Was male ich heute?"}, {L"Kunst er lett!", L"Art is easy!", L"Kunst ist einfach!"}, {L"Følg godt med nå!", L"Watch closely now!", L"Schau gut zu!"},
    {L"Oi! Den lever!", L"Whoa! It's alive!", L"Huch! Es lebt!"}, {L"Dette var ikke planen!", L"That wasn't the plan!", L"Das war nicht der Plan!"}, {L"Hjelp!", L"Help!", L"Hilfe!"}, {L"Jeg tegner visst litt for bra!", L"I must be drawing too well!", L"Ich male wohl etwas zu gut!"}, {L"Hei på deg! Snill, sant?", L"Hello, you! Friendly, right?", L"Na du? Du bist doch lieb, oder?"},
    {L"Nøff! Nøff!", L"Oink! Oink!", L"Grunz! Grunz!"}, {L"Trøøøt!", L"Toooot!", L"Törööö!"}, {L"Voff!", L"Woof!", L"Wuff!"}, {L"Klukk, klukk!", L"Cluck, cluck!", L"Gack, gack!"}, {L"Mjau!", L"Meow!", L"Miau!"}, {L"Den vil bare ha musa di!", L"It just wants your mouse!", L"Sie will nur deine Maus!"},
    {L"Til deg!", L"For you!", L"Für dich!"}, {L"Å, så snilt!", L"Aw, how sweet!", L"Oh, wie lieb!"}, {L"Ssss!", L"Ssss!", L"Zisch!"}, {L"Visste du at frosker ikke k...", L"Did you know that frogs can't...", L"Wusstest du, dass Frösche nie..."}, {L"Hei! Det var min snakkeb...", L"Hey! That was my speech bu...", L"He! Das war meine Sprechbl..."}, {L"Raaap!", L"Buuurp!", L"Rülps!"},
    {L"Her er jeg!", L"Here I am!", L"Hier bin ich!"}, {L"Blipp blopp!", L"Bleep bloop!", L"Piep piep!"}, {L"Det kilte!", L"That tickled!", L"Das hat gekitzelt!"}, {L"Jeg trenger en sol!", L"I need a sun!", L"Ich brauche eine Sonne!"}, {L"Mye bedre!", L"Much better!", L"Viel besser!"}, {L"Oi, oi, oi!", L"Oh no, oh no!", L"Oje, oje!"}, {L"MÅÅÅL!", L"GOOOAL!", L"TOOOR!"},
    {L"Jeg er den ekte!", L"I'm the real one!", L"Ich bin der Echte!"}, {L"Nei, JEG er den ekte!", L"No, I'M the real one!", L"Nein, ICH bin der Echte!"}, {L"Hva har du GJORT?", L"What have you DONE?", L"Was hast du GETAN?"}, {L"Kunst er vanskelig ...", L"Art is hard ...", L"Kunst ist schwer ..."}, {L"Så fin jeg er!", L"I'm so pretty!", L"Bin ich schön!"}, {L"Slipp meg ut!", L"Let me out!", L"Lass mich raus!"},
};
static const Word* findWord(const wchar_t* s) { for (auto& w : words) if (!wcscmp(w.no, s)) return &w; return 0; }
static const wchar_t* tr(const wchar_t* s) { const Word* w = lang == NO ? 0 : findWord(s); return !w ? s : lang == EN ? w->en : w->de; }
static inline std::wstring tr(const wchar_t* s, const std::wstring& a, const std::wstring& b = L"") {
    std::wstring o; for (const wchar_t* p = tr(s); *p; p++) if (*p == L'%' && (p[1] == L'1' || p[1] == L'2')) o += *++p == L'1' ? a : b; else o += *p;
    return o;
}
