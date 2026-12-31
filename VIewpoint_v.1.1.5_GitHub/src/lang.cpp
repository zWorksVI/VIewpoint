// Erzeugte Texttabelle, siehe lang.h.
#include "lang.h"
#include "settings.h"

namespace vp::lang {
const char* const kLangNames[kLangs] = {"Deutsch", "English", "Français", "Español", "Italiano", "Português", "Polski", "Türkçe", "Русский"};
namespace {
const char* const kText[Count][kLangs] = {
    {"Kamera", "Camera", "Caméra", "Cámara", "Camera", "Câmera", "Kamera", "Kamera", "Камера"},
    {"Zielen", "Aiming", "Visée", "Apuntar", "Mira", "Mira", "Celowanie", "Nişan", "Прицел"},
    {"Fahrzeug", "Vehicle", "Véhicule", "Vehículo", "Veicolo", "Veículo", "Pojazd", "Araç", "Транспорт"},
    {"Allgemein", "General", "Général", "General", "Generale", "Geral", "Ogólne", "Genel", "Общее"},
    {"Werte für", "Settings for", "Réglages pour", "Ajustes para", "Valori per", "Ajustes para", "Ustawienia dla", "Ayarlar", "Настройки для"},
    {"Alle Waffen", "All weapons", "Toutes les armes", "Todas las armas", "Tutte le armi", "Todas as armas", "Każda broń", "Tüm silahlar", "Всё оружие"},
    {"Diese Waffe", "This weapon", "Cette arme", "Esta arma", "Quest'arma", "Esta arma", "Ta broń", "Bu silah", "Это оружие"},
    {"Eigene Kamera für Waffe", "Own camera per weapon", "Caméra propre à l'arme", "Cámara propia del arma", "Camera propria dell'arma", "Câmera própria da arma", "Własna kamera broni", "Silaha özel kamera", "Своя камера оружия"},
    {"Die Werte unten gelten dann nur für diese Waffe", "The values below then apply to this weapon only", "Les valeurs ci-dessous ne valent que pour cette arme", "Los valores de abajo solo valen para esta arma", "I valori sotto valgono solo per quest'arma", "Os valores abaixo valem só para esta arma", "Wartości poniżej dotyczą tylko tej broni", "Aşağıdaki değerler yalnız bu silah için geçerli", "Значения ниже только для этого оружия"},
    {"Sichtfeld", "Field of view", "Champ de vision", "Campo de visión", "Campo visivo", "Campo de visão", "Pole widzenia", "Görüş açısı", "Поле зрения"},
    {"Größer = mehr im Bild", "Higher = you see more", "Plus grand = vue plus large", "Mayor = se ve más", "Più alto = vedi di più", "Maior = vê mais", "Więcej = szerszy widok", "Yüksek = daha geniş görüş", "Больше = шире обзор"},
    {"Augenhöhe", "Eye height", "Hauteur des yeux", "Altura de ojos", "Altezza occhi", "Altura dos olhos", "Wysokość oczu", "Göz yüksekliği", "Высота глаз"},
    {"Kamera höher oder tiefer", "Camera higher or lower", "Caméra plus haut ou plus bas", "Cámara más alta o más baja", "Camera più alta o più bassa", "Câmera mais alta ou baixa", "Kamera wyżej lub niżej", "Kamerayı yükselt veya alçalt", "Камера выше или ниже"},
    {"Abstand vorne", "Forward offset", "Avance", "Avance", "Avanzamento", "Avanço", "Wysunięcie", "İleri mesafe", "Вынос вперёд"},
    {"Kamera vor oder hinter dem Gesicht", "Camera in front of or behind the face", "Caméra devant ou derrière le visage", "Cámara delante o detrás de la cara", "Camera davanti o dietro il viso", "Câmera à frente ou atrás do rosto", "Kamera przed lub za twarzą", "Kamera yüzün önünde veya arkasında", "Камера перед лицом или за ним"},
    {"Seitlich", "Sideways", "Latéral", "Lateral", "Laterale", "Lateral", "W bok", "Yana", "Вбок"},
    {"Nach rechts (+) oder links (-)", "To the right (+) or left (-)", "Vers la droite (+) ou la gauche (-)", "Derecha (+) o izquierda (-)", "A destra (+) o sinistra (-)", "Direita (+) ou esquerda (-)", "W prawo (+) lub lewo (-)", "Sağa (+) veya sola (-)", "Вправо (+) или влево (-)"},
    {"Kopf-Schnitt beim Zielen", "Head cut while aiming", "Coupe de tête en visée", "Recorte de cabeza al apuntar", "Taglio testa in mira", "Corte da cabeça na mira", "Cięcie głowy w celowaniu", "Nişanda kafa kesimi", "Отсечение головы"},
    {"Höher: Kopf weg. Niedriger: mehr von der Waffe", "Higher: hides head. Lower: shows more weapon", "Haut : cache la tête. Bas : plus d'arme visible", "Alto: oculta la cabeza. Bajo: más arma visible", "Alto: nasconde la testa. Basso: più arma", "Alto: esconde a cabeça. Baixo: mais arma", "Wyżej: ukrywa głowę. Niżej: więcej broni", "Yüksek: kafa gizli. Düşük: silah daha çok", "Выше: без головы. Ниже: больше оружия"},
    {"Zielmodus", "Aim mode", "Mode de visée", "Modo de apuntado", "Modalità mira", "Modo de mira", "Tryb celowania", "Nişan modu", "Режим прицела"},
    {"Was du beim Zielen siehst", "What you see while aiming", "Ce que vous voyez en visant", "Lo que ves al apuntar", "Cosa vedi mentre miri", "O que você vê ao mirar", "Co widzisz podczas celowania", "Nişan alırken ne görürsün", "Что видно при прицеливании"},
    {"Spielansicht", "Game view", "Vue du jeu", "Vista del juego", "Vista del gioco", "Visão do jogo", "Widok gry", "Oyun görünümü", "Вид игры"},
    {"Ego", "First person", "Première personne", "Primera persona", "Prima persona", "Primeira pessoa", "Z oczu", "Birinci şahıs", "От первого лица"},
    {"Visier", "Down sights", "Organes de visée", "Mira del arma", "Mirino", "Alça de mira", "Przyrządy", "Gez-arpacık", "Через прицел"},
    {"Visier-Zoom", "Sight zoom", "Zoom du viseur", "Zoom de la mira", "Zoom mirino", "Zoom da mira", "Przybliżenie", "Nişan yakınlaştırma", "Зум прицела"},
    {"Kleiner = näher ran", "Lower = more zoom", "Plus petit = plus de zoom", "Menor = más zoom", "Più basso = più zoom", "Menor = mais zoom", "Mniej = większy zoom", "Düşük = daha yakın", "Меньше = ближе"},
    {"Visier-Höhe", "Sight height", "Hauteur du viseur", "Altura de la mira", "Altezza mirino", "Altura da mira", "Wysokość przyrządów", "Nişan yüksekliği", "Высота прицела"},
    {"Visier-Seite", "Sight side", "Décalage du viseur", "Lado de la mira", "Lato mirino", "Lado da mira", "Przesunięcie boczne", "Nişan yanı", "Прицел вбок"},
    {"Visier-Abstand", "Sight distance", "Distance du viseur", "Distancia de la mira", "Distanza mirino", "Distância da mira", "Odległość przyrządów", "Nişan mesafesi", "Дистанция прицела"},
    {"Wird für jede Waffe einzeln gespeichert", "Saved separately for each weapon", "Enregistré pour chaque arme", "Se guarda por arma", "Salvato per ogni arma", "Salvo para cada arma", "Zapisywane osobno dla broni", "Her silah için ayrı kaydedilir", "Сохраняется для каждого оружия"},
    {"Cockpit-Blick", "Cockpit view", "Vue cockpit", "Vista de cabina", "Vista abitacolo", "Visão do cockpit", "Widok z kabiny", "Kokpit görünümü", "Вид из салона"},
    {"Blick folgt dem Fahrzeug", "View follows the vehicle", "La vue suit le véhicule", "La vista sigue al vehículo", "La vista segue il veicolo", "A visão segue o veículo", "Widok podąża za pojazdem", "Görüş aracı takip eder", "Взгляд следует за машиной"},
    {"Sichtfeld", "Field of view", "Champ de vision", "Campo de visión", "Campo visivo", "Campo de visão", "Pole widzenia", "Görüş açısı", "Поле зрения"},
    {"Sitzhöhe", "Seat height", "Hauteur du siège", "Altura del asiento", "Altezza sedile", "Altura do banco", "Wysokość fotela", "Koltuk yüksekliği", "Высота сиденья"},
    {"Sitz vor/zurück", "Seat forward/back", "Siège avant/arrière", "Asiento adelante/atrás", "Sedile avanti/indietro", "Banco frente/trás", "Fotel przód/tył", "Koltuk ileri/geri", "Сиденье вперёд/назад"},
    {"Sitz seitlich", "Seat sideways", "Siège latéral", "Asiento lateral", "Sedile laterale", "Banco lateral", "Fotel w bok", "Koltuk yana", "Сиденье вбок"},
    {"Sitzposition anpassen", "Adjust your seating position", "Ajuster la position assise", "Ajusta la posición del asiento", "Regola la posizione di guida", "Ajuste a posição do banco", "Dopasuj pozycję siedzenia", "Oturma konumunu ayarla", "Положение на сиденье"},
    {"Neigung mitnehmen", "Follow tilt", "Suivre l'inclinaison", "Seguir inclinación", "Segui inclinazione", "Acompanhar inclinação", "Przechyły kamery", "Eğimi takip et", "Наклон камеры"},
    {"0 % = Horizont bleibt gerade", "0 % = horizon stays level", "0 % = horizon stable", "0 % = horizonte nivelado", "0 % = orizzonte fermo", "0 % = horizonte nivelado", "0 % = poziomy horyzont", "0 % = ufuk düz kalır", "0 % = горизонт ровный"},
    {"Mausempfindlichkeit", "Mouse sensitivity", "Sensibilité souris", "Sensibilidad del ratón", "Sensibilità mouse", "Sensibilidade do mouse", "Czułość myszy", "Fare hassasiyeti", "Чувствительность мыши"},
    {"Umschauen im Fahrzeug", "Looking around in vehicles", "Regarder autour dans le véhicule", "Mirar alrededor en el vehículo", "Guardarsi intorno nel veicolo", "Olhar ao redor no veículo", "Rozglądanie się w pojeździe", "Araçta etrafa bakma", "Осмотр в машине"},
    {"Zurück zur Mitte", "Recenter after", "Recentrage après", "Centrar tras", "Ricentra dopo", "Centralizar após", "Powrót na środek", "Merkeze dönüş", "Возврат к центру"},
    {"Wartezeit, bis der Blick nach vorne geht", "Delay before the view faces forward again", "Délai avant de regarder devant", "Espera antes de mirar al frente", "Attesa prima di guardare avanti", "Espera antes de olhar para frente", "Czas do powrotu widoku", "Öne dönmeden önceki süre", "Пауза перед возвратом взгляда"},
    {"Sprache", "Language", "Langue", "Idioma", "Lingua", "Idioma", "Język", "Dil", "Язык"},
    {"Sprache des Menüs", "Menu language", "Langue du menu", "Idioma del menú", "Lingua del menu", "Idioma do menu", "Język menu", "Menü dili", "Язык меню"},
    {"Profil", "Profile", "Profil", "Perfil", "Profilo", "Perfil", "Profil", "Profil", "Профиль"},
    {"Sichtfeld, Ruhe und Tempo-Effekt auf einmal", "Sets view, smoothing and speed effect at once", "Règle vue, stabilité et effet vitesse", "Ajusta vista, suavidad y velocidad", "Imposta vista, stabilità e velocità", "Ajusta visão, suavidade e velocidade", "Ustawia widok, płynność i efekt", "Görüş, yumuşatma ve hız efekti", "Обзор, плавность и эффект скорости"},
    {"Standard", "Default", "Standard", "Estándar", "Standard", "Padrão", "Standard", "Standart", "Стандарт"},
    {"Realistisch", "Realistic", "Réaliste", "Realista", "Realistico", "Realista", "Realistyczny", "Gerçekçi", "Реализм"},
    {"Filmisch", "Cinematic", "Cinéma", "Cine", "Cinema", "Cinema", "Filmowy", "Sinematik", "Кино"},
    {"Kamera-Ruhe", "Camera smoothing", "Stabilisation", "Suavizado", "Stabilizzazione", "Suavização", "Stabilizacja", "Kamera yumuşatma", "Сглаживание"},
    {"Höher = weniger Wackeln beim Laufen", "Higher = less shake while walking", "Plus haut = moins de secousses", "Más alto = menos temblor", "Più alto = meno scosse", "Maior = menos tremor", "Więcej = mniej drgań", "Yüksek = daha az sallantı", "Больше = меньше тряски"},
    {"Tempo-Effekt", "Speed effect", "Effet de vitesse", "Efecto de velocidad", "Effetto velocità", "Efeito de velocidade", "Efekt prędkości", "Hız efekti", "Эффект скорости"},
    {"Bild wird beim Rennen und Fahren weiter", "View widens when running or driving", "La vue s'élargit avec la vitesse", "La vista se amplía al correr o conducir", "La vista si allarga con la velocità", "A visão se amplia na velocidade", "Widok szerszy w biegu i jeździe", "Koşarken görüş genişler", "Обзор шире на скорости"},
    {"Körper dreht mit", "Body follows view", "Le corps suit la vue", "El cuerpo sigue la vista", "Il corpo segue la vista", "Corpo segue a visão", "Ciało podąża za widokiem", "Gövde bakışı takip eder", "Тело следует за взглядом"},
    {"Im Stand dreht sich die Figur mit", "Your character turns with you when standing", "Le personnage tourne à l'arrêt", "El personaje gira estando quieto", "Il personaggio si gira da fermo", "O personagem vira quando parado", "Postać obraca się w miejscu", "Dururken karakter döner", "Персонаж поворачивается на месте"},
    {"Zurücksetzen", "Reset page", "Réinitialiser", "Restablecer", "Ripristina", "Redefinir", "Resetuj", "Sıfırla", "Сбросить"},
    {"Enter: Werte dieser Seite auf Standard", "Enter: restore this page's defaults", "Entrée : valeurs par défaut", "Enter: valores por defecto", "Invio: valori predefiniti", "Enter: valores padrão", "Enter: wartości domyślne", "Enter: varsayılan değerler", "Enter: значения по умолчанию"},
    {"An", "On", "Oui", "Sí", "Sì", "Sim", "Wł.", "Açık", "Вкл"},
    {"Aus", "Off", "Non", "No", "No", "Não", "Wył.", "Kapalı", "Выкл"},
    {"Zuerst eine Waffe in die Hand nehmen", "Hold a weapon first", "Prenez d'abord une arme", "Primero empuña un arma", "Prima impugna un'arma", "Primeiro pegue uma arma", "Najpierw weź broń", "Önce bir silah al", "Сначала возьмите оружие"},
    {"Pfeile ändern   Enter wählen   Backspace speichern", "Arrows adjust   Enter select   Backspace save", "Flèches régler   Entrée choisir   Backspace sauver", "Flechas ajustar   Enter elegir   Backspace guardar", "Frecce regola   Invio scegli   Backspace salva", "Setas ajustar   Enter escolher   Backspace salvar", "Strzałki zmiana   Enter wybór   Backspace zapis", "Oklar ayar   Enter seç   Backspace kaydet", "Стрелки менять   Enter выбор   Backspace сохранить"},
    {"Links/Rechts: Seite wechseln", "Left/Right: switch page", "Gauche/Droite : changer de page", "Izquierda/Derecha: cambiar página", "Sinistra/Destra: cambia pagina", "Esquerda/Direita: mudar página", "Lewo/Prawo: zmień stronę", "Sol/Sağ: sayfa değiştir", "Влево/вправо: страница"},
    {"Viewpoint: gespeichert", "Viewpoint: saved", "Viewpoint : enregistré", "Viewpoint: guardado", "Viewpoint: salvato", "Viewpoint: salvo", "Viewpoint: zapisano", "Viewpoint: kaydedildi", "Viewpoint: сохранено"},
    {"Viewpoint: zurückgesetzt", "Viewpoint: reset", "Viewpoint : réinitialisé", "Viewpoint: restablecido", "Viewpoint: ripristinato", "Viewpoint: redefinido", "Viewpoint: zresetowano", "Viewpoint: sıfırlandı", "Viewpoint: сброшено"},
    {"Viewpoint: an", "Viewpoint: on", "Viewpoint : activé", "Viewpoint: activado", "Viewpoint: attivo", "Viewpoint: ligado", "Viewpoint: włączony", "Viewpoint: açık", "Viewpoint: включён"},
    {"Viewpoint: aus", "Viewpoint: off", "Viewpoint : désactivé", "Viewpoint: desactivado", "Viewpoint: disattivato", "Viewpoint: desligado", "Viewpoint: wyłączony", "Viewpoint: kapalı", "Viewpoint: выключен"},
    {"Belegung","Controls","Touches","Controles","Comandi","Controles","Sterowanie","Kontrol","Управление"},
    {"Taste: Perspektive","Key: view","Touche : vue","Tecla: vista","Tasto: vista","Tecla: visão","Klawisz: widok","Tuş: bakış","Клавиша: вид"},
    {"Taste: Menü","Key: menu","Touche : menu","Tecla: menú","Tasto: menu","Tecla: menu","Klawisz: menu","Tuş: menü","Клавиша: меню"},
    {"Pad: Perspektive","Pad: view","Manette : vue","Mando: vista","Pad: vista","Controle: visão","Pad: widok","Pad: bakış","Геймпад: вид"},
    {"Pad: Menü","Pad: menu","Manette : menu","Mando: menú","Pad: menu","Controle: menu","Pad: menu","Pad: menü","Геймпад: меню"},
    {"Enter/A, dann Taste oder Pad-Kombi loslassen","Enter/A, then press and release key or combo","Entrée/A puis touche ou combinaison","Enter/A y luego tecla o combinación","Invio/A poi tasto o combinazione","Enter/A e depois tecla ou combinação","Enter/A, potem klawisz lub kombinacja","Enter/A, sonra tuş veya kombinasyon","Enter/A, затем кнопка или сочетание"},
    {"Zielkorrektur","Aim alignment","Alignement","Alineación","Allineamento","Alinhamento","Korekta celowania","Nişan düzeltme","Коррекция прицела"},
    {"Bildmitte am Zielpunkt des Spiels ausrichten","Center on the game aim point","Centrer sur le point visé","Centrar en el objetivo","Centra sul bersaglio","Centralizar no alvo","Wyśrodkuj na celu","Hedefi ortala","Центрировать на цели"},
    {"Eigenes Ziel-Sichtfeld","Custom aim FOV","Champ de visée personnalisé","Campo de visión al apuntar","FOV di mira","Campo de visão ao mirar","Pole widzenia przy celowaniu","Nişan görüş açısı","Угол обзора при прицеливании"},
    {"Aus übernimmt das Sichtfeld der Kamera","Off uses the normal camera FOV","Désactivé : champ de la caméra","Desactivado usa la vista normal","Se spento usa il FOV normale","Desligado usa a visão normal","Wyłączone używa zwykłego pola","Kapalıyken normal görüş açısı","Выкл. — обычный угол обзора"},
    {"Zusätzlicher Versatz beim Zielen für alle Waffen","Extra aim offset for all weapons","Décalage en visée pour toutes les armes","Ajuste al apuntar para todas las armas","Offset di mira per tutte le armi","Ajuste de mira para todas as armas","Przesunięcie dla wszystkich broni","Tüm silahlar için nişan farkı","Смещение прицела для всего оружия"},
    {"Übergang","Transition","Transition","Transición","Transizione","Transição","Przejście","Geçiş","Переход"},
    {"Dauer beim Zielen und Loslassen","Time to aim in and out","Durée de transition de la visée","Duración al apuntar y soltar","Durata entrata e uscita dalla mira","Tempo ao mirar e soltar","Czas wejścia i wyjścia","Nişana geçiş ve çıkış süresi","Длительность входа и выхода"},
    {"Adaptiver Nahschnitt","Adaptive near clip","Plan proche adaptatif","Recorte adaptativo","Taglio adattivo","Corte adaptativo","Adaptacyjne odcinanie","Uyarlanabilir kesim","Адаптивное отсечение"},
    {"Mehr Platz für Arme und Waffen zu Fuß","Keep nearby arms and weapons in view on foot","Garde les bras et les armes en vue à pied","Mantiene visibles los brazos y las armas a pie","Mantiene visibili braccia e armi a piedi","Mantém braços e armas visíveis a pé","Poprawia widoczność rąk i broni na piechotę","Yaya iken kolları ve silahı görünür tutar","Улучшает видимость рук и оружия пешком"},
    {"XeSS FG-Modus","XeSS FG mode","Mode XeSS FG","Modo XeSS FG","Modalità XeSS FG","Modo XeSS FG","Tryb XeSS FG","XeSS FG modu","Режим XeSS FG"},
    {"Bei Schattenflackern. Auto prüft die XeSS-FG-DLL in Tequila.","For shadow flicker. Auto checks for the XeSS FG DLL in Tequila.","Pour les ombres instables. Auto détecte la DLL XeSS FG dans Tequila.","Para sombras inestables. Auto detecta la DLL XeSS FG en Tequila.","Per le ombre instabili. Auto rileva la DLL XeSS FG in Tequila.","Para sombras instáveis. Auto detecta a DLL XeSS FG no Tequila.","Na migotanie cieni. Auto wykrywa DLL XeSS FG w Tequila.","Gölge titremesi için. Auto, Tequila içinde XeSS FG DLL arar.","При мерцании теней. Авто ищет DLL XeSS FG в Tequila."},
    {"Eigene Kamera je Modell","Per-vehicle camera","Caméra par modèle","Cámara por modelo","Camera per modello","Câmera por modelo","Kamera dla modelu","Modele özel kamera","Камера для модели"},
    {"Diese Einstellungen nur für dieses Fahrzeugmodell speichern","Save these settings only for this vehicle model","Enregistrer les réglages pour ce modèle uniquement","Guardar los ajustes solo para este modelo","Salva le impostazioni solo per questo modello","Salvar ajustes apenas para este modelo","Zapisz ustawienia tylko dla tego modelu","Ayarları yalnızca bu model için kaydet","Сохранить настройки только для этой модели"},
    {"Alle Fahrzeuge","All vehicles","Tous les véhicules","Todos los vehículos","Tutti i veicoli","Todos os veículos","Wszystkie pojazdy","Tüm araçlar","Все транспортные средства"},
    {"Zum Einrichten in ein Fahrzeug einsteigen","Enter a vehicle to set up its camera","Montez dans un véhicule pour régler sa caméra","Entra en un vehículo para ajustar su cámara","Entra in un veicolo per regolare la camera","Entre em um veículo para ajustar a câmera","Wsiądź do pojazdu, aby ustawić kamerę","Kamera ayarı için bir araca bin","Сядьте в транспорт, чтобы настроить камеру"},
    {"Werte aller Fahrzeuge übernehmen","Use shared vehicle settings","Reprendre les réglages communs","Usar ajustes generales","Usa le impostazioni comuni","Usar ajustes gerais","Użyj wspólnych ustawień","Ortak ayarları kullan","Применить общие настройки"},
    {"Update-Prüfung","Update check","Mises à jour","Buscar actualizaciones","Verifica aggiornamenti","Verificar atualizações","Sprawdzaj aktualizacje","Güncelleme kontrolü","Проверка обновлений"},
    {"Beim Start auf GitHub prüfen, ohne Download","Check GitHub at startup without downloading","Vérifier GitHub au démarrage sans télécharger","Consultar GitHub al iniciar sin descargar","Controlla GitHub all’avvio senza scaricare","Consultar GitHub ao iniciar sem baixar","Sprawdź GitHub przy starcie bez pobierania","Başlarken GitHub’ı kontrol et, indirme yapma","Проверять GitHub при запуске без скачивания"},
    {"Prüfe GitHub …","Checking GitHub…","Vérification de GitHub…","Consultando GitHub…","Verifica GitHub…","Consultando GitHub…","Sprawdzanie GitHub…","GitHub kontrol ediliyor…","Проверка GitHub…"},
    {"Kein neues Update auf GitHub","No new update on GitHub","Aucune mise à jour sur GitHub","Sin novedades en GitHub","Nessun aggiornamento su GitHub","Sem novidades no GitHub","Brak aktualizacji na GitHub","GitHub’da güncelleme yok","На GitHub нет обновлений"},
    {"Update auf GitHub","Update on GitHub","Mise à jour sur GitHub","Actualización en GitHub","Aggiornamento su GitHub","Atualização no GitHub","Aktualizacja na GitHub","GitHub’da güncelleme","Обновление на GitHub"},
    {"GitHub-Prüfung fehlgeschlagen","GitHub check failed","Échec de la vérification GitHub","No se pudo consultar GitHub","Verifica GitHub non riuscita","Falha ao consultar o GitHub","Nie udało się sprawdzić GitHub","GitHub kontrolü başarısız","Не удалось проверить GitHub"},
};
int system() {
    switch (GetUserDefaultUILanguage() & 0x3FF) {
        case 0x07: return 0;   // Deutsch
        case 0x0C: return 2;
        case 0x0A: return 3;
        case 0x10: return 4;
        case 0x16: return 5;
        case 0x15: return 6;
        case 0x1F: return 7;
        case 0x19: return 8;
        default: return 1;     // Englisch
    }
}
}  // namespace
int current() {
    return cfg.lang >= 0 && cfg.lang <= kLangs-1 ? static_cast<int>(cfg.lang + 0.5f) : system();
}
const char* tr(Id id) { return kText[id][current()]; }
}  // namespace vp::lang
