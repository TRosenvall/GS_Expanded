#!/usr/bin/env python3
"""Book 1's text for the expanded build.

Writes one catalogue, The Lost Age's messages followed by The Broken Seal's,
and the header Book 1's code names its messages by.

  merge_text.py LANG

  games/book1/text/LANG.po           the catalogue the expanded build encodes
  games/book1/include/b1_msg_ids.h   The Broken Seal's message names

The Broken Seal's messages keep their order, so a line still follows the one
before it (MsgValeWake + 1). Each is renamed MsgB1..., since the two games
share names (MsgValeWake is MsgB1ValeWake). Book 1's code writes the names as The Broken Seal does, as
values:

  * a name only The Broken Seal has is its own message, MsgB1...;
  * a name both games have is The Lost Age's message, since those are the
    bases of the tables Book 1 shares (MsgItemName + an item).
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ENTRY = re.compile(r'msgctxt "(\w+)"\nmsgid "(\d+)"\n')


# Messages neither game has.
# The playtest build's number, shown on the File Screen under Credits, Golden
# Sun: Expanded, so that the build on a phone can be told from the last one.
# Raised by one in tools/gs-book1/playtest.txt before each playtest is cut.
PLAYTEST = (Path(__file__).resolve().parent / "playtest.txt").read_text().strip()

# Each message as {language: pages}, a page a list of lines; a language without
# one takes the English. A plain string is a single line with no page break (a
# menu row). The translations are the expanded build's own, not Camelot's.
def _credits(test, decompilation, design, playtesting, programming):
    return [["Golden Sun: Expanded", f"{test} {PLAYTEST}"], [decompilation, "Pascal Pixel"],
            [design, playtesting, "Tarosie"], [playtesting, "NeoRhaek", "MrEmptySet"],
            ["Xeyzov_Qayly", "PyroBob", "IcyFire90"], ["cdubb_2"], [programming, "Claude"]]


EXTRA = [
    # After "Save your adventure?" at the end of Book 1, in place of "You
    # cannot resume your adventure with this data.": the file goes on.
    ("MsgGsBook1SaveLeadsToBook2", {
        "en": [["Continue from this data", "to begin The Lost Age."]],
        "de": [["Mit diesem Spielstand geht", "es in Buch 2 weiter."]],
        "es": [["Continúa con estos datos", "para empezar el Libro 2."]],
        "fr": [["Continuez avec ces données", "pour commencer le Livre 2."]],
        "it": [["Continua da questi dati", "per iniziare il Libro 2."]],
        "ja": [["このデータの つづきから", "失われし時代が はじまります"]]}),
    # Battle, when the file chosen is the other book's.
    ("MsgGsArenaNeedsBook1File", {
        "en": [["Only a Book 1 file can enter", "Book 1's arena for now."]],
        "de": [["Nur ein Spielstand aus Buch 1", "darf in die Arena von Buch 1."]],
        "es": [["Solo un archivo del Libro 1", "entra en su arena por ahora."]],
        "fr": [["Seul un fichier du Livre 1", "entre dans son arène."]],
        "it": [["Solo un file del Libro 1", "entra nella sua arena."]],
        "ja": [["このアリーナは 1のデータ", "だけが つかえます"]]}),
    ("MsgGsArenaNeedsBook2File", {
        "en": [["This file has not reached", "The Lost Age."]],
        "de": [["Dieser Spielstand hat", "Buch 2 noch nicht erreicht."]],
        "es": [["Este archivo aún no ha", "llegado al Libro 2."]],
        "fr": [["Ce fichier n'a pas encore", "atteint le Livre 2."]],
        "it": [["Questo file non ha ancora", "raggiunto il Libro 2."]],
        "ja": [["このデータは まだ", "失われし時代に いっていません"]]}),
    # Battle, when the file chosen has no Djinni: both games keep such a file
    # out of Battle.
    ("MsgGsArenaNeedsDjinni", {
        "en": [["Battle is not open to this", "file yet. It has no Djinn."]],
        "de": [["Kampf ist hier noch nicht", "möglich: keine Dschinns."]],
        "es": [["Aún no puedes combatir con", "este archivo: no tiene Djinns."]],
        "fr": [["Combat impossible avec ce", "fichier: il n'a aucun Djinn."]],
        "it": [["Niente lotta con questo", "file: non ha nessun Djinn."]],
        "ja": [["このデータは まだバトルが", "できません ジンがいません"]]}),
    # Code, the File Screen's option in Update's place.
    ("MsgGsCodeFinishBook1", {
        "en": [["Finish Book 1 to get", "this file's code."]],
        "de": [["Beende Buch 1, um den Code", "dieses Spielstands zu sehen."]],
        "es": [["Termina el Libro 1 para", "obtener la clave del archivo."]],
        "fr": [["Terminez le Livre 1 pour", "obtenir le code du fichier."]],
        "it": [["Finisci il Libro 1 per", "avere il codice del file."]],
        "ja": [["1をクリアすると", "パスワードが でます"]]}),
    ("MsgGsCodeNone", {
        "en": [["This file began on default", "data. It has no code."]],
        "de": [["Dieser Spielstand begann mit", "Standarddaten: kein Code."]],
        "es": [["Este archivo empezó sin", "datos: no tiene clave."]],
        "fr": [["Ce fichier a commencé sans", "données: il n'a pas de code."]],
        "it": [["Questo file è iniziato senza", "dati: non ha codice."]],
        "ja": [["このデータには", "パスワードが ありません"]]}),
    ("MsgGsCodeBook1Enters", {
        "en": [["A code is entered in", "The Lost Age."]],
        "de": [["Ein Code wird in Buch 2", "eingegeben."]],
        "es": [["Las claves se introducen", "en el Libro 2."]],
        "fr": [["Un code s'entre dans", "le Livre 2."]],
        "it": [["Un codice si inserisce", "nel Libro 2."]],
        "ja": [["パスワードは 失われし時代で", "いれます"]]}),
    ("MsgGsCodeAfterReunion", {
        "en": [["A code can no longer be", "entered for this file."]],
        "de": [["Hier kann kein Code mehr", "eingegeben werden."]],
        "es": [["Ya no se puede introducir", "una clave en este archivo."]],
        "fr": [["On ne peut plus entrer de", "code pour ce fichier."]],
        "it": [["Non si può più inserire un", "codice per questo file."]],
        "ja": [["このデータには もう", "パスワードを いれられません"]]}),
    # Extras' last row, the expanded build's own page: the playtest's number,
    # then the names of those who made it.
    ("MsgGsExpandedCredits", {
        "en": _credits("Playtest", "Decompilation", "Design and direction", "Playtesting",
                       "Programming"),
        "de": _credits("Testversion", "Dekompilierung", "Design und Leitung", "Spieltests",
                       "Programmierung"),
        "es": _credits("Versión de prueba", "Descompilación", "Diseño y dirección",
                       "Pruebas de juego", "Programación"),
        "fr": _credits("Version de test", "Décompilation", "Conception et direction",
                       "Tests de jeu", "Programmation"),
        "it": _credits("Versione di prova", "Decompilazione", "Design e direzione",
                       "Test di gioco", "Programmazione"),
        "ja": _credits("テストばん", "デコンパイル", "デザイン ディレクション", "テストプレイ",
                       "プログラム")}),
    # The rows of the File Screen's menus (mnBookMenuChooseRow): the two books,
    # Extras' four rows and Code's two.
    ("MsgGsMenuBook1", {
        "en": "Book 1: The Broken Seal", "de": "Buch 1: Das gebrochene Siegel",
        "es": "Libro 1: El Sello Roto", "fr": "Livre 1: Le Sceau brisé",
        "it": "Libro 1: Il Sigillo Infranto", "ja": "1: 開かれし封印"}),
    ("MsgGsMenuBook2", {
        "en": "Book 2: The Lost Age", "de": "Buch 2: Die vergessene Epoche",
        "es": "Libro 2: La Edad Perdida", "fr": "Livre 2: L'âge perdu",
        "it": "Libro 2: L'Era Perduta", "ja": "2: 失われし時代"}),
    ("MsgGsMenuCreditsBook1", {
        "en": "Credits: The Broken Seal", "de": "Abspann: Buch 1", "es": "Créditos: Libro 1",
        "fr": "Crédits: Livre 1", "it": "Titoli: Libro 1", "ja": "スタッフロール 1"}),
    ("MsgGsMenuStoryBook2", {
        "en": "Prologue: The Lost Age", "de": "Prolog: Buch 2", "es": "Prólogo: Libro 2",
        "fr": "Prologue: Livre 2", "it": "Prologo: Libro 2", "ja": "プロローグ 2"}),
    ("MsgGsMenuCreditsBook2", {
        "en": "Credits: The Lost Age", "de": "Abspann: Buch 2", "es": "Créditos: Libro 2",
        "fr": "Crédits: Livre 2", "it": "Titoli: Libro 2", "ja": "スタッフロール 2"}),
    # The Japanese font is wider: the full name does not fit the row.
    ("MsgGsMenuExpanded", {"en": "Golden Sun: Expanded", "ja": "Expanded"}),
    ("MsgGsMenuCodeShow", {
        "en": "Show this file's code", "de": "Code dieses Spielstands",
        "es": "Ver la clave del archivo", "fr": "Voir le code du fichier",
        "it": "Mostra il codice del file", "ja": "パスワードをみる"}),
    ("MsgGsMenuCodeEnter", {
        "en": "Enter a code", "de": "Code eingeben", "es": "Introducir una clave",
        "fr": "Entrer un code", "it": "Inserisci un codice", "ja": "パスワードをいれる"}),
]

# The File Screen's two icon labels: Extras, under The Lost Age's unused Send
# icon, and Code, in Update's place.
LABEL_EXTRAS = {"en": "Extras", "de": "Extras", "es": "Extras", "fr": "Bonus", "it": "Extra",
                "ja": "おまけ"}
LABEL_CODE = {"en": "Code", "de": "Code", "es": "Clave", "fr": "Code", "it": "Codice",
              "ja": "パスワード"}


def message(pages):
    """A message's msgstr lines, from its pages of lines or its single row."""
    if isinstance(pages, str):
        return f'msgstr "{pages}"'
    lines = ['msgstr ""']
    for page in pages:
        lines += [f'"{line}\\n"' for line in page[:-1]] + [f'"{page[-1]}{{page_break}}"']
    return "\n".join(lines)


def entries(path):
    """A catalogue's header and its messages as (name, id, text) in order."""
    text = path.read_text()
    first = ENTRY.search(text).start()
    found = list(ENTRY.finditer(text))
    rows = []
    for i, m in enumerate(found):
        end = found[i + 1].start() if i + 1 < len(found) else len(text)
        rows.append((m.group(1), int(m.group(2)), text[m.end():end].rstrip("\n")))
    return text[:first], rows


def main():
    lang = sys.argv[1]
    header, tla = entries(ROOT / f"games/tla/text/{lang}.po")
    _, tbs = entries(ROOT / f"games/tbs/text/{lang}.po")
    assert [row[1] for row in tla] == list(range(len(tla)))
    assert [row[1] for row in tbs] == list(range(len(tbs)))
    shared = {row[0] for row in tla}

    # The File Screen's Credits icon is The Lost Age's unused Send icon, so
    # its label is the Send command's name (MsgCommandName + 30).
    credits = next(row[1] for row in tla if row[0] == "MsgCommandName") + 30
    out = [header.rstrip("\n"), ""]
    for name, number, text in tla:
        if number == credits:
            text = f'msgstr "{LABEL_EXTRAS[lang]}"'
        # Update, the icon after it, is the expanded build's Code.
        if number == credits + 1:
            text = f'msgstr "{LABEL_CODE[lang]}"'
        out += [f'msgctxt "{name}"', f'msgid "{number:05d}"', text, ""]
    for name, number, text in tbs:
        if name != "message":
            name = "MsgB1" + name[3:]
        # The Broken Seal's dash is a message code The Lost Age's engine no
        # longer draws (its code 24). Written out as The Broken Seal draws it:
        # in English the font's code 143, a line that runs into a hyphen, which
        # The Lost Age's font kept; in German, Spanish, French and Italian a
        # hyphen between spaces. The Japanese decoders keep the code, in both
        # games.
        if lang == "en":
            text = text.replace("{em_dash}", "\u008f-")
        elif lang != "ja":
            text = text.replace("{em_dash}", " - ")
        out += [f'msgctxt "{name}"', f'msgid "{number + len(tla):05d}"', text, ""]
    # The expanded build's own messages, after both games': numbered on from
    # The Broken Seal's last.
    for offset, (name, texts) in enumerate(EXTRA):
        out += [f'msgctxt "{name}"', f'msgid "{len(tla) + len(tbs) + offset:05d}"',
                message(texts.get(lang, texts["en"])), ""]
    write(ROOT / f"games/book1/text/{lang}.po", "\n".join(out))

    lines = [
        "/* The Broken Seal's message names for Book 1's code, written by",
        " * tools/gs-book1/merge_text.py: do not edit. */",
        "#ifndef BOOK1_MSG_IDS_H",
        "#define BOOK1_MSG_IDS_H",
        '#include "text/msg_ids.h"',
    ]
    for name, _, _ in tbs:
        if name == "message":
            continue
        if name in shared:
            lines.append(f"#define {name} ((s32){name})")
        else:
            lines.append(f"#define {name} ((s32)MsgB1{name[3:]})")
            lines.append(f"#define TEXT_MESSAGE_NUMBER_{name} "
                         f"TEXT_MESSAGE_NUMBER_MsgB1{name[3:]}")
    lines += ["#endif", ""]
    write(ROOT / "games/book1/include/b1_msg_ids.h", "\n".join(lines))


def write(path, text):
    """Leaves an unchanged file alone, so nothing rebuilds for it."""
    path.parent.mkdir(parents=True, exist_ok=True)
    if not path.exists() or path.read_text() != text:
        path.write_text(text)


if __name__ == "__main__":
    main()
