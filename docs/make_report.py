#!/usr/bin/env python3
"""Builds Project-Report-Document-Indexer.pdf.

Run from the repository root:
    python3 -m pip install reportlab
    python3 docs/make_report.py

The cover logo is stored in docs/assets/fast-nuces-logo.png.

The report describes the simple, standard-library version of the engine
(vector / map / unordered_map / queue / priority_queue / sort) and does not
contain the viva quick-reference section.
"""

import os

from reportlab.lib import colors
from reportlab.lib.colors import HexColor
from reportlab.lib.enums import TA_CENTER, TA_JUSTIFY, TA_LEFT, TA_RIGHT
from reportlab.lib.pagesizes import A4
from reportlab.lib.styles import ParagraphStyle
from reportlab.graphics.shapes import Circle, Drawing, Line, String
from reportlab.platypus import (
    BaseDocTemplate, CondPageBreak, Frame, PageTemplate, Paragraph, Spacer, Table,
    TableStyle, Preformatted, PageBreak, HRFlowable, KeepTogether, Image,
)

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "Project-Report-Document-Indexer.pdf")

# The visual language follows the supplied FAST-NUCES COAL report: serif
# typography, a restrained blue table header, and simple page furniture.
NAVY = HexColor("#222222")
ACCENT = HexColor("#404040")
STEEL = HexColor("#404040")
LIGHT = HexColor("#DCE6F1")
GRID = HexColor("#808080")
WHITE = colors.white
DARK = colors.black

PAGE_W, PAGE_H = A4
MARGIN_X = 72
MARGIN_TOP = 72
MARGIN_BOTTOM = 70
CONTENT_W = PAGE_W - 2 * MARGIN_X
LOGO = os.path.join(ROOT, "docs", "assets", "fast-nuces-logo.png")

S = {}
S["h1"] = ParagraphStyle("h1", fontName="Times-Bold", fontSize=14, leading=18,
                         textColor=DARK, spaceBefore=10, spaceAfter=7, keepWithNext=1)
S["h2"] = ParagraphStyle("h2", fontName="Times-Bold", fontSize=12, leading=15,
                         textColor=DARK, spaceBefore=10, spaceAfter=5, keepWithNext=1)
S["body"] = ParagraphStyle("body", fontName="Times-Roman", fontSize=11, leading=14.4,
                           textColor=DARK, alignment=TA_JUSTIFY, spaceAfter=7)
S["bullet"] = ParagraphStyle("bullet", parent=S["body"], leftIndent=16, bulletIndent=4,
                             spaceAfter=4, alignment=TA_LEFT)
S["caption"] = ParagraphStyle("caption", fontName="Times-Italic", fontSize=9.5, leading=12,
                              alignment=TA_CENTER, textColor=DARK, spaceBefore=5, spaceAfter=8)
S["th"] = ParagraphStyle("th", fontName="Times-Bold", fontSize=9, leading=11,
                         textColor=DARK)
S["td"] = ParagraphStyle("td", fontName="Times-Roman", fontSize=9, leading=11.3,
                         textColor=DARK)
S["tdr"] = ParagraphStyle("tdr", parent=S["td"], alignment=TA_RIGHT)
S["tdc"] = ParagraphStyle("tdc", parent=S["td"], alignment=TA_CENTER)
S["code"] = ParagraphStyle("code", fontName="Courier", fontSize=7.2, leading=9.6,
                           textColor=DARK, leftIndent=6)
S["cover_label"] = ParagraphStyle("cover_label", fontName="Times-Bold", fontSize=11,
                                  leading=13.5, textColor=DARK)
S["cover_value"] = ParagraphStyle("cover_value", fontName="Times-Roman", fontSize=11,
                                  leading=13.5, textColor=DARK)

VERDICT = {k: "<b>%s</b>" % k for k in ("CRITICAL", "HIGH", "MEDIUM", "LOW")}


# --------------------------------------------------------------------------
# building blocks
# --------------------------------------------------------------------------
def P(text, style="body"):
    return Paragraph(text, S[style])


def bullets(items):
    return [Paragraph(t, S["bullet"], bulletText="\u2022") for t in items]


def H1(number, title):
    return [CondPageBreak(85), Paragraph("%s. %s" % (number, title), S["h1"])]


def H2(number, title):
    return Paragraph("%s&nbsp;&nbsp;%s" % (number, title), S["h2"])


def cell(text, style="td"):
    return Paragraph(text, S[style])


def make_table(header, rows, widths, right=(), center=(), header_bg=LIGHT, repeat=1):
    data = []
    if header:
        data.append([cell(h, "th") for h in header])
    for row in rows:
        data.append([cell(str(value), "tdr" if i in right else
                          ("tdc" if i in center else "td"))
                     for i, value in enumerate(row)])
    t = Table(data, colWidths=widths, repeatRows=repeat if header else 0,
              hAlign="CENTER")
    cmds = [
        ("VALIGN", (0, 0), (-1, -1), "MIDDLE"),
        ("GRID", (0, 0), (-1, -1), 0.4, GRID),
        ("TOPPADDING", (0, 0), (-1, -1), 4),
        ("BOTTOMPADDING", (0, 0), (-1, -1), 4),
        ("LEFTPADDING", (0, 0), (-1, -1), 5),
        ("RIGHTPADDING", (0, 0), (-1, -1), 5),
    ]
    if header:
        cmds.append(("BACKGROUND", (0, 0), (-1, 0), header_bg))
    t.setStyle(TableStyle(cmds))
    return t


def code_block(text):
    # Fit the longest line without clipping; use a larger size for short listings.
    longest = max(map(len, text.splitlines()), default=1)
    font_size = min(8.5, (CONTENT_W - 12) / (0.6 * max(longest, 1)))
    style = ParagraphStyle("listing", parent=S["code"], fontSize=font_size,
                           leading=font_size * 1.3)
    return Preformatted(text, style)


def capped(flowable, text):
    """Tables have captions above; illustrations and listings have them below."""
    caption = P(text, "caption")
    if text.startswith("Table "):
        return KeepTogether([caption, flowable, Spacer(1, 7)])
    return KeepTogether([flowable, caption])


# --------------------------------------------------------------------------
# page decoration
# --------------------------------------------------------------------------
def draw_page(canvas_obj, doc):
    """A quiet running header and centered page number, excluding the cover."""
    if doc.page == 1:
        return
    canvas_obj.saveState()
    canvas_obj.setFillColor(STEEL)
    canvas_obj.setFont("Times-Roman", 9)
    canvas_obj.drawString(MARGIN_X, PAGE_H - 45,
                          "CL-2001 Data Structures | Final Project Report")
    canvas_obj.setStrokeColor(HexColor("#BFBFBF"))
    canvas_obj.setLineWidth(0.5)
    canvas_obj.line(MARGIN_X, PAGE_H - 55, PAGE_W - MARGIN_X, PAGE_H - 55)
    canvas_obj.drawCentredString(PAGE_W / 2, 42, "Page %d" % doc.page)
    canvas_obj.restoreState()


# --------------------------------------------------------------------------
# story
# --------------------------------------------------------------------------

def graph_figure():
    """Small picture of the similarity graph at t = 0.35."""
    W, H = CONTENT_W, 118
    d = Drawing(W, H)
    scale = CONTENT_W / 485
    d.scale(scale, 1)
    nodes = {
        "ali": (70, 82, True),
        "faisal": (215, 82, True),
        "bilal": (142, 28, True),
        "hamza": (330, 56, False),
        "sara": (450, 88, False),
        "zainab": (450, 24, False),
    }
    edges = [("ali", "faisal"), ("ali", "bilal"), ("bilal", "faisal")]
    for a, b in edges:
        d.add(Line(nodes[a][0], nodes[a][1], nodes[b][0], nodes[b][1],
                   strokeColor=ACCENT, strokeWidth=2.2))
    for name, (x, y, in_cluster) in nodes.items():
        d.add(Circle(x, y, 18,
                     fillColor=LIGHT if in_cluster else WHITE,
                     strokeColor=NAVY if in_cluster else STEEL,
                     strokeWidth=1.2))
        d.add(String(x, y - 2.6, name,
                     fontName="Times-Bold" if in_cluster else "Times-Roman",
                     fontSize=6.6, fillColor=NAVY if in_cluster else STEEL,
                     textAnchor="middle"))
    d.add(Line(20, 4, 46, 4, strokeColor=ACCENT, strokeWidth=2.2))
    d.add(String(52, 1.5, "score >= 0.35", fontName="Times-Roman", fontSize=8,
                 fillColor=STEEL))
    return d


story = []

# ---- cover page -----------------------------------------------------------
cover_center = ParagraphStyle("cover_center", fontName="Times-Roman", fontSize=12,
                              leading=16, alignment=TA_CENTER, textColor=DARK)
cover_university = ParagraphStyle("cover_university", parent=cover_center,
                                  fontName="Times-Bold", fontSize=16, leading=19)
cover_campus = ParagraphStyle("cover_campus", parent=cover_center,
                              fontName="Times-Bold", fontSize=13, leading=17)
cover_title = ParagraphStyle("cover_title", parent=cover_center,
                             fontName="Times-Bold", fontSize=18, leading=22)
logo = Image(LOGO, width=223.2, height=58.34, mask="auto", hAlign="CENTER")
story += [
    Spacer(1, 46), logo, Spacer(1, 8),
    Paragraph("National University of Computer and Emerging Sciences", cover_university),
    Paragraph("Karachi Campus", cover_campus),
    Spacer(1, 13),
    Paragraph("CL-2001 Data Structures", cover_center),
    Paragraph("3rd Semester &nbsp;|&nbsp; BCS-3C", cover_center),
    Spacer(1, 15),
    Paragraph("FINAL PROJECT REPORT", cover_title),
    Spacer(1, 17),
]
info_rows = [
    ("Project Title", "Document Indexer &amp; Plagiarism Detection Engine"),
    ("Student 1", "Muhammad Anas (25K-0899)"),
    ("Student 2", "Syed Alyan Hussain (25K-0648)"),
    ("Course", "Data Structures (CL-2001)"),
    ("Semester / Section", "3rd Semester / BCS-3C"),
    ("Instructor", "Muhammad Qasim Keeryo"),
    ("Submission Date", "November 2026"),
]
info = Table([[cell(k, "cover_label"), cell(v, "cover_value")] for k, v in info_rows],
             colWidths=[CONTENT_W * 0.38, CONTENT_W * 0.62], hAlign="CENTER")
info.setStyle(TableStyle([
    ("VALIGN", (0, 0), (-1, -1), "MIDDLE"),
    ("GRID", (0, 0), (-1, -1), 0.6, GRID),
    ("BACKGROUND", (0, 0), (0, -1), LIGHT),
    ("LEFTPADDING", (0, 0), (-1, -1), 6),
    ("RIGHTPADDING", (0, 0), (-1, -1), 6),
    ("TOPPADDING", (0, 0), (-1, -1), 5),
    ("BOTTOMPADDING", (0, 0), (-1, -1), 5),
]))
story += [info, PageBreak(),
          Paragraph("Part B: Final Project Report", S["h1"])]

# ---- 1. executive summary -------------------------------------------------
story += H1("1", "Executive Summary")
story.append(P(
    "This report explains a small command-line program that indexes a folder of source or text "
    "files and then reports which files look copied. The program is written in C++17 and uses "
    "only the normal standard-library containers &mdash; <font face='Courier'>vector</font>, "
    "<font face='Courier'>map</font>, <font face='Courier'>unordered_map</font>, "
    "<font face='Courier'>queue</font>, <font face='Courier'>priority_queue</font> &mdash; "
    "together with <font face='Courier'>sort</font> and "
    "<font face='Courier'>using namespace std;</font>, so every line can be read and explained "
    "without any extra helper framework."))
story.append(P(
    "The engine reads every supported file, splits it into lowercase words with their real line "
    "numbers, builds an inverted index of word &rarr; files, turns each file into a small set of "
    "rolling-hash fingerprints over 5-word windows, and compares the fingerprint sets with "
    "Jaccard similarity. Every pair above the threshold is then checked word by word with the "
    "Knuth&ndash;Morris&ndash;Pratt (KMP) algorithm so the report can show the exact copied "
    "line ranges instead of a bare score."))
story.append(P(
    "On the six-file ground-truth corpus (15 document pairs) the program indexes 523 words in "
    "0.20 ms, compares all 15 pairs and verifies the matches in 0.53 ms, flags exactly the six "
    "copied pairs (verbatim 1.000, renamed 0.444, partial 0.302, weak 0.167) and leaves both "
    "honest submissions below the threshold. The automated suite passes 82 of 82 checks, and "
    "the whole codebase is five files long."))

# ---- 2. problem statement -------------------------------------------------
story += H1("2", "Problem Statement &amp; Design Goals")
story.append(P(
    "Checking dozens of lab submissions by hand is slow and easy to get wrong, especially when "
    "someone renames a function, adds a comment, or copies only half of a solution. Formally, "
    "given documents D = {d<sub>1</sub>, &hellip;, d<sub>n</sub>}, a window size k and a "
    "threshold t, the program must list every pair (d<sub>i</sub>, d<sub>j</sub>) whose "
    "similarity is at least t, ordered from most to least similar, together with evidence that "
    "can be checked in the files themselves."))
story += bullets([
    "<b>Simple code:</b> use plain standard containers and normal loops &mdash; no custom "
    "wrapper classes &mdash; so the logic is easy to read, explain and modify.",
    "<b>Fast first pass:</b> filter candidate pairs with rolling-hash fingerprints of k-word "
    "windows before doing any expensive text comparison.",
    "<b>Real evidence:</b> never print a score alone; always show the matching line ranges in "
    "both files.",
    "<b>Measured results:</b> report running time, comparison counts and score sensitivity so "
    "every design choice is backed by data.",
])

# ---- 3. architecture ------------------------------------------------------
story += H1("3", "System Architecture &amp; File Layout")
story.append(P(
    "The program is five short files. Each stage of the pipeline uses one clear tool, which is "
    "the main reason the code stays easy to follow."))
arch_rows = [
    ("<font face='Courier'>src/ds.h</font>",
     "<font face='Courier'>Document</font> (words, line numbers, normalised text), "
     "<font face='Courier'>Occurrence</font>, <font face='Courier'>MatchedSpan</font>, "
     "<font face='Courier'>PairResult</font> and the word hash function"),
    ("<font face='Courier'>src/algorithms.h</font>",
     "Brute Force, KMP (with LPS table) and Rabin&ndash;Karp string search with comparison "
     "counters, plus binary search on a sorted word list"),
    ("<font face='Courier'>src/engine.h</font>",
     "Tokenizer, folder loader, inverted index, rolling-hash fingerprints, Jaccard and "
     "containment scoring, KMP span verification, clustering and the evaluation dashboard"),
    ("<font face='Courier'>src/main.cpp</font>",
     "Ten-option interactive menu and the one-command <font face='Courier'>--eval</font> mode"),
    ("<font face='Courier'>tests/test_all.cpp</font>",
     "Unit and end-to-end tests covering the tokenizer, index, algorithms, scoring and clusters"),
]
story.append(capped(
    make_table(["File", "Responsibility"], arch_rows,
                            [CONTENT_W * 0.24, CONTENT_W * 0.76])
    ,
    "Table 1: The five-file codebase (builds with one <font face='Courier'>g++</font> "
                   "command or with CMake)."
))

pipeline_rows = [
    ("1. Load", "Walk the folder and sort the file paths", "<font face='Courier'>recursive_directory_iterator</font>, <font face='Courier'>sort</font>"),
    ("2. Tokenize", "Lowercase words, drop comments, keep line numbers", "hand-written loop"),
    ("3. Index", "word &rarr; files that contain it, plus A&ndash;Z vocabulary",
     "<font face='Courier'>unordered_map</font>, <font face='Courier'>map</font>"),
    ("4. Fingerprint", "One rolling hash per 5-word window, de-duplicated", "<font face='Courier'>unordered_set</font>"),
    ("5. Compare", "Two-pointer intersection, Jaccard score, KMP span check", "hand-written"),
    ("6. Rank &amp; cluster", "Sort pairs, take Top-K, find copied groups", "<font face='Courier'>sort</font>, <font face='Courier'>priority_queue</font>, BFS"),
]
story.append(capped(
    make_table(["Stage", "What happens", "Tool used"], pipeline_rows,
                            [CONTENT_W * 0.17, CONTENT_W * 0.50, CONTENT_W * 0.33])
    ,
    "Table 2: Six-stage pipeline and the tool used at each stage."
))

# ---- 4. containers --------------------------------------------------------
story += H1("4", "Standard Containers Used in the Engine")
story.append(P(
    "Each container was picked because it answers one question directly, so the code needs no "
    "extra bookkeeping."))
container_rows = [
    ("<font face='Courier'>vector&lt;Document&gt;</font>",
     "Stores the loaded files, their words and line numbers",
     "O(1) index, O(1) amortised append"),
    ("<font face='Courier'>unordered_map&lt;string, vector&lt;Occurrence&gt;&gt;</font>",
     "The inverted index: which files contain a word, how often, and at which first line",
     "O(1) average lookup"),
    ("<font face='Courier'>map&lt;string, int&gt;</font>",
     "Vocabulary and document frequency; keys stay sorted A&ndash;Z by themselves",
     "O(log U) insert / lookup"),
    ("<font face='Courier'>queue&lt;int&gt;</font>",
     "Breadth-first search over the similarity graph to find copied groups",
     "O(1) push / pop"),
    ("<font face='Courier'>priority_queue&lt;ScoreItem&gt;</font>",
     "Top-K most suspicious pairs, biggest score always on top",
     "O(log P) push / pop"),
    ("<font face='Courier'>sort</font> / <font face='Courier'>lower_bound</font>",
     "Ranking pairs and searching the sorted vocabulary",
     "O(n log n) / O(log U)"),
    ("<font face='Courier'>filesystem</font> iterator",
     "Reads every supported file inside a folder, with a 2 MB size limit",
     "O(number of files)"),
]
story.append(capped(
    make_table(["Container", "Job in the program", "Cost"],
                            container_rows, [CONTENT_W * 0.36, CONTENT_W * 0.42, CONTENT_W * 0.22])
    ,
    "Table 3: Containers used (U = unique words, P = flagged pairs)."
))

story.append(H2("4.1", "Why these choices are simple to follow"))
story += bullets([
    "<b>Hash map for the word index.</b> Searching a word is the most frequent operation, and "
    "the map gives it in constant time on average; the insertion itself is one line: "
    "<font face='Courier'>index[word].push_back(occ);</font>",
    "<b>Ordered map for the vocabulary.</b> Because <font face='Courier'>map</font> keeps keys "
    "sorted, the A&ndash;Z word list needs no sorting step and binary search works on it "
    "immediately.",
    "<b>Heap for Top-K.</b> The instructor usually looks at the worst few pairs, so the program "
    "pops only K items from the <font face='Courier'>priority_queue</font> instead of sorting "
    "everything.",
    "<b>Queue plus adjacency list for clusters.</b> Two files are connected when their score "
    "reaches the threshold; BFS then visits each connected group once, which reveals a whole "
    "copying ring rather than one pair.",
    "<b>Free functions instead of classes.</b> Tokenizing, searching, scoring and clustering are "
    "ordinary functions in three header files, so a reader can open the file that matches the "
    "question and follow it top to bottom without jumping through layers of abstraction.",
    "<b>One loop per idea.</b> Each stage is a single loop over a container: index the words, "
    "hash the windows, intersect the fingerprints, visit the graph. There is no hidden second "
    "pass and no custom iterator to learn.",
])

story.append(KeepTogether([
    P("A short excerpt shows how little code the index needs:", "body"),
    code_block(
        "unordered_map<string, vector<Occurrence>> index;   // word -> files\n"
        "map<string, int> vocabulary;                        // word -> document count\n"
        "\n"
        "for (size_t d = 0; d < docs.size(); d++)\n"
        "    for (size_t i = 0; i < docs[d].words.size(); i++)\n"
        "        index[docs[d].words[i]].push_back({(int)d, docs[d].lines[i], 1});"),
    P("Code 1: Building the inverted index &mdash; a nested loop over normal containers.",
      "caption"),
]))

# ---- 5. algorithms --------------------------------------------------------
story += H1("5", "Core Algorithms &amp; Detection Method")
story.append(H2("5.1", "Rolling-hash fingerprints"))
story.append(P(
    "A single word says little about copying, but a sequence of words does. Each document is "
    "therefore cut into windows of k = 5 consecutive words, and every window is reduced to one "
    "64-bit number. The first window is hashed in O(k); after that the hash is updated in O(1) "
    "by removing the word that leaves the window and adding the word that enters it:"))
story.append(code_block(
    "H_next = ( ( H_curr - h_out * B^(k-1) mod M + M ) * B + h_in ) mod M\n"
    "\n"
    "B = 131 (base),  M = 1 000 000 007 (prime),  k = 5 (window size)"))
story.append(P(
    "The window hashes of one document are stored in an "
    "<font face='Courier'>unordered_set</font> (so repeated windows count once), copied into a "
    "sorted <font face='Courier'>vector</font>, and compared with the other document's sorted "
    "list by a two-pointer scan. The intersection therefore costs O(|A| + |B|) instead of "
    "O(|A| &times; |B|)."))

story.append(H2("5.2", "Similarity score and KMP verification"))
story.append(P(
    "For two documents whose unique fingerprint sets are F(A) and F(B), the program computes "
    "Jaccard similarity |F(A) &cap; F(B)| / |F(A) &cup; F(B)| and containment "
    "|F(A) &cap; F(B)| / min(|F(A)|, |F(B)|). Containment matters because a short copied "
    "solution pasted into a much longer file would otherwise look harmless."))
story.append(P(
    "Because hashes can in theory collide, a pair above the threshold is verified word by word: "
    "every 6-word chunk of the first file is searched in the second file with KMP, and only "
    "matches that start and end on word boundaries are accepted. Neighbouring chunks are merged "
    "into one span, which is printed as a pair of line ranges such as "
    "<font face='Courier'>ali.cpp lines 1-32 == faisal.cpp lines 1-32</font>."))

verdict_rows = [
    ("CRITICAL", "&ge; 0.75", "Near-verbatim or identical submission; review immediately"),
    ("HIGH", "0.40 &ndash; 0.74", "Heavy copying, usually with renamed functions or extra comments"),
    ("MEDIUM", "0.20 &ndash; 0.39", "A large block of code shared between the two files"),
    ("LOW", "0.08 &ndash; 0.19", "Small overlap or common boilerplate; check the KMP spans"),
]
story.append(capped(
    make_table(["Verdict", "Jaccard range", "What it means for the instructor"],
                            verdict_rows, [CONTENT_W * 0.17, CONTENT_W * 0.22, CONTENT_W * 0.61],
                            center=(1,))
    ,
    "Table 4: Verdict bands used for the printed report."
))

story.append(H2("5.3", "Tokenization rules"))
story.append(P(
    "During loading, <font face='Courier'>//</font> and "
    "<font face='Courier'>/* &hellip; */</font> comments are removed from source files, so "
    "adding or deleting comments cannot hide a copy. Everything else is split on any character "
    "that is not a letter, digit or underscore, converted to lowercase, and stored together with "
    "the line number it came from. That line number is what later turns a match into readable "
    "evidence."))
story.append(P(
    "For example, <font face='Courier'>int total = 0;</font> becomes three words &mdash; "
    "<font face='Courier'>int</font>, <font face='Courier'>total</font>, "
    "<font face='Courier'>0</font> &mdash; all tagged with the same line number, so a later "
    "match can be shown as an exact pair of lines instead of a bare score."))

algo_rows = [
    ("Brute Force", "Baseline phrase search; counts every character comparison", "O(n&middot;m)", "O(1)"),
    ("KMP", "Linear phrase search with an LPS prefix table; also verifies copied spans", "O(n+m)", "O(m)"),
    ("Rabin&ndash;Karp", "Rolling-hash phrase search; compares characters only on a hash hit", "O(n+m) avg", "O(1)"),
    ("Rolling hash", "Turns each k-word window into one number, updated in O(1) per slide", "O(W)", "O(W)"),
    ("Jaccard scan", "Two-pointer intersection of two sorted fingerprint lists", "O(|A|+|B|)", "O(1)"),
    ("BFS", "Finds connected groups of files whose score reaches the threshold", "O(V+E)", "O(V)"),
    ("Binary search", "Looks a word up in the sorted vocabulary", "O(log U)", "O(1)"),
]
story.append(capped(
    make_table(["Algorithm", "Purpose in the engine", "Time", "Space"],
                            algo_rows, [CONTENT_W * 0.19, CONTENT_W * 0.55,
                                        CONTENT_W * 0.14, CONTENT_W * 0.12],
                            center=(2, 3))
    ,
    "Table 5: The seven algorithms behind the results (W = words, U = unique words, "
                   "V/E = graph vertices and edges)."
))
# ---- 6. evaluation --------------------------------------------------------
story += H1("6", "Experimental Evaluation &amp; Plagiarism Results")
story.append(P(
    "The corpus in <font face='Courier'>samples/students/</font> contains six submissions that "
    "imitate a real class: <font face='Courier'>ali.cpp</font> is the original; "
    "<font face='Courier'>faisal.cpp</font> is a verbatim copy of it; "
    "<font face='Courier'>bilal.cpp</font> is a copy with renamed functions and added comments; "
    "<font face='Courier'>hamza.cpp</font> copies only the first two functions; and "
    "<font face='Courier'>sara.cpp</font> (linked list) and "
    "<font face='Courier'>zainab.txt</font> (bubble-sort pseudocode) are independent work. "
    "Together they are 523 words, 102 distinct words and 15 document pairs."))

pair_rows = [
    ("1", "ali.cpp / faisal.cpp", "1.000", "1.000", "98", "L1&ndash;32 == L1&ndash;32", VERDICT["CRITICAL"]),
    ("2", "ali.cpp / bilal.cpp", "0.444", "0.615", "76", "L1&ndash;4, L4&ndash;12, L12&ndash;13 (+2)", VERDICT["HIGH"]),
    ("3", "bilal.cpp / faisal.cpp", "0.444", "0.615", "76", "L1&ndash;7, L7&ndash;15, L15&ndash;16 (+2)", VERDICT["HIGH"]),
    ("4", "ali.cpp / hamza.cpp", "0.302", "0.506", "49", "L1&ndash;17 == L1&ndash;17, L19&ndash;20", VERDICT["MEDIUM"]),
    ("5", "faisal.cpp / hamza.cpp", "0.302", "0.506", "49", "L1&ndash;17 == L1&ndash;17, L19&ndash;20", VERDICT["MEDIUM"]),
    ("6", "bilal.cpp / hamza.cpp", "0.167", "0.312", "46", "L1&ndash;7, L7&ndash;15 (+2)", VERDICT["LOW"]),
]
story.append(capped(
    make_table(["#", "Document pair", "Jaccard", "Contain.", "Words",
                             "Verified KMP spans", "Verdict"],
                            pair_rows,
                            [CONTENT_W * 0.05, CONTENT_W * 0.25, CONTENT_W * 0.10,
                             CONTENT_W * 0.10, CONTENT_W * 0.09, CONTENT_W * 0.28,
                             CONTENT_W * 0.13],
                            right=(2, 3), center=(0, 4))
    ,
    "Table 6: All pairs above the 0.08 threshold at k = 5. Every copied relationship "
                   "is flagged and both independent files stay below the threshold."
))

story.append(P(
    "<b>Classification quality.</b> Of the 15 possible pairs, all 6 copied pairs are flagged in "
    "the correct severity order and all 9 independent pairs (any pair that includes "
    "<font face='Courier'>sara.cpp</font> or <font face='Courier'>zainab.txt</font>) score below "
    "0.08. That gives 100% precision, 100% recall and F1 = 1.00 on this corpus."))

story.append(P(
    "<b>Speed.</b> Indexing the 523 words takes 0.20 ms and comparing all 15 pairs, including "
    "the six KMP verifications, takes 0.53 ms. The index holds 483 fingerprints in 127 hash "
    "buckets, a load factor of 0.80."))
story.append(H2("6.1", "Reading one result line by line"))
story.append(P(
    "The first line of the output, <font face='Courier'>ali.cpp / faisal.cpp Jaccard = 1.000 "
    "&hellip; 98 words</font>, is worth translating into plain language: the two files produce "
    "exactly the same set of 5-word windows, so every window of the first file is also present "
    "in the second one; the sets are equal, hence the score 1.000 on both Jaccard and "
    "containment. The KMP pass then confirms it character by character and reports "
    "<font face='Courier'>lines 1-32 == lines 1-32</font>, i.e. the whole 98-word file is the "
    "same. A score alone would already be suspicious, but the line range makes the result "
    "self-evident and impossible to argue with."))

# ---- 7. benchmarks --------------------------------------------------------
story += H1("7", "Sensitivity &amp; Component Benchmarks")
story.append(H2("7.1", "Effect of the window size k"))
k_rows = [
    ("ali.cpp / faisal.cpp &nbsp;(verbatim)", "1.000", "1.000", "1.000", "1.000", "1.000"),
    ("ali.cpp / bilal.cpp &nbsp;(renamed)", "0.592", "0.517", "0.444", "0.373", "0.333"),
    ("bilal.cpp / faisal.cpp &nbsp;(renamed)", "0.592", "0.517", "0.444", "0.373", "0.333"),
    ("ali.cpp / hamza.cpp &nbsp;(partial)", "0.413", "0.347", "0.302", "0.286", "0.274"),
    ("faisal.cpp / hamza.cpp &nbsp;(partial)", "0.413", "0.347", "0.302", "0.286", "0.274"),
    ("bilal.cpp / hamza.cpp &nbsp;(weak)", "0.283", "0.216", "0.167", "0.132", "0.103"),
]
story.append(capped(
    make_table(["Pair", "k = 3", "k = 4", "k = 5 (default)", "k = 6", "k = 7"],
                            k_rows,
                            [CONTENT_W * 0.35, CONTENT_W * 0.13, CONTENT_W * 0.13,
                             CONTENT_W * 0.13, CONTENT_W * 0.13, CONTENT_W * 0.13],
                            right=(1, 2, 3, 4, 5))
    ,
    "Table 7: Jaccard score against window size. Small k accepts accidental short "
                   "matches; large k loses sensitivity once a single identifier is renamed. "
                   "k = 5 keeps the six copied pairs clearly above the rest."
))

story.append(H2("7.2", "Brute Force vs. KMP vs. Rabin&ndash;Karp"))
story.append(P(
    "All three search algorithms were run on the same query, "
    "<font face='Courier'>\"int numbers int count\"</font>, over the six normalised documents. "
    "They agree on the answer &mdash; the same four files &mdash; which cross-checks their "
    "correctness, while their cost profiles differ:"))
sm_rows = [
    ("Brute Force", "4", "3,295", "&asymp; 4&ndash;7 ms", "Simple double loop; fine on short text, worst case O(n&middot;m)"),
    ("KMP", "4", "2,969", "&asymp; 4&ndash;6 ms", "Never moves backwards in the text; guaranteed O(n+m)"),
    ("Rabin&ndash;Karp", "4", "252", "&asymp; 21 ms", "92.4% fewer character comparisons, but the modulo arithmetic costs time"),
]
story.append(capped(
    make_table(["Algorithm", "Files found", "Character comparisons", "1,000 runs", "Observation"],
                            sm_rows,
                            [CONTENT_W * 0.16, CONTENT_W * 0.12, CONTENT_W * 0.19,
                             CONTENT_W * 0.16, CONTENT_W * 0.37],
                            right=(1, 2, 3), center=(1,))
    ,
    "Table 8: String-matching benchmark on the demo corpus (timings vary by a "
                   "millisecond or two between runs; comparison counts are exact)."
))

story.append(H2("7.3", "Copied clusters"))
story.append(P(
    "At a threshold of 0.35 the similarity graph has 6 vertices and 3 edges "
    "(ali&ndash;faisal, ali&ndash;bilal, bilal&ndash;faisal). One BFS run finds exactly one "
    "cluster, <font face='Courier'>{ali.cpp, faisal.cpp, bilal.cpp}</font>, which separates the "
    "full and renamed copies from the partial copy (hamza.cpp) and from the two honest files. "
    "This is the practical value of the graph stage: it reports a group of students who share "
    "code instead of three separate pairs."))

story.append(Spacer(1, 8))
story.append(capped(graph_figure(),
                    "Figure 1: Similarity graph at threshold 0.35 (file names shown without "
                    "their extension). Ali, Faisal and Bilal are linked into one cluster; Hamza, "
                    "Sara and Zainab sit outside it."))

# ---- 8. testing -----------------------------------------------------------
story += H1("8", "Verification &amp; Automated Testing")
story.append(P(
    "One self-contained suite, <font face='Courier'>tests/test_all.cpp</font>, checks every layer "
    "from the tokenizer up to the end-to-end detection results. It compiles with "
    "<font face='Courier'>-Wall -Wextra -Werror</font> and prints a pass or fail line for each "
    "check:"))
test_rows = [
    ("1", "Tokenizer", "Comment stripping, lowercasing, line numbers, symbol splitting", "13", "PASS"),
    ("2", "Folder loading", "Six files found and sorted, 523 words, normalised text, error handling", "11", "PASS"),
    ("3", "Word index", "Lookups, per-file counts, document frequency, A&ndash;Z vocabulary", "10", "PASS"),
    ("4", "Binary search", "Found word, missing word, correct position", "3", "PASS"),
    ("5", "String matching", "Seven cases plus Brute Force == KMP == Rabin&ndash;Karp parity", "16", "PASS"),
    ("6", "Fingerprints", "Sorted fingerprint sets, identical files, unrelated file, edge sizes", "7", "PASS"),
    ("7", "Detection", "Six flagged pairs, top score 1.000, 98 matched words, no false positives", "13", "PASS"),
    ("8", "Ranking tools", "Heap order and descending sort of scores", "3", "PASS"),
    ("9", "Clusters", "One cluster of three files, threshold behaviour", "6", "PASS"),
]
story.append(capped(
    make_table(["#", "Test group", "What is verified", "Checks", "Status"],
                            test_rows,
                            [CONTENT_W * 0.05, CONTENT_W * 0.17, CONTENT_W * 0.58,
                             CONTENT_W * 0.10, CONTENT_W * 0.10],
                            center=(0, 3, 4))
    ,
    "Table 9: 82 automated checks, all passing."
))

story.append(P("Real output of the two programs:", "body"))
story.append(capped(
    code_block(
        "$ ./test_all\n"
        "Running Document Indexer & Plagiarism Detector Tests...\n"
        "...\n"
        "Result: 82/82 checks passed.\n"
        "\n"
        "$ ./plag-detect samples/students --eval\n"
        "Loaded 6 file(s), 523 words, 102 distinct words (0.20 ms)\n"
        "[1] CORPUS & PLAGIARISM DETECTION (k = 5)\n"
        "    Documents: 6 | Total words: 523 | Unique words: 102 | Pairs checked: 15 | Flagged: 6\n"
        "    1  ali.cpp / faisal.cpp    Jaccard=1.000  Contain=1.000  Words=98   [CRITICAL]\n"
        "       KMP match: ali.cpp lines 1-32 == faisal.cpp lines 1-32 (98 words)\n"
        "    2  ali.cpp / bilal.cpp     Jaccard=0.444  Contain=0.615  Words=76   [HIGH]\n"
        "    ...\n"
        "[6] SIMILARITY GRAPH CLUSTERS (BFS, threshold >= 0.35)\n"
        "    Documents: 6 | Clusters: 1\n"
        "    Cluster 1: ali.cpp, faisal.cpp, bilal.cpp")
    ,
    "Code 2: Terminal output of the test suite and the built-in evaluator."
))

# ---- 9. limitations -------------------------------------------------------
story += H1("9", "Limitations &amp; Future Work")
limit_rows = [
    ("Paraphrasing or rewritten logic",
     "The program compares word sequences, not meaning, so a genuine rewrite is not detected",
     "Compare normalised syntax trees (AST) instead of raw words"),
    ("Renaming every identifier",
     "Renamed variables break the 5-word windows that cover them (score falls from 1.000 to 0.444)",
     "Replace user identifiers with one placeholder before fingerprinting"),
    ("Shared boilerplate",
     "Common headers and starter code raise the score on very small files",
     "Ignore template lines and weight rare words more heavily"),
    ("Very large archives",
     "Comparing every pair grows as O(n&sup2;) in the number of documents",
     "Use winnowing (MOSS-style) and an index of fingerprints"),
]
story.append(capped(
    make_table(["Known limitation", "Cause", "Planned improvement"],
                            limit_rows,
                            [CONTENT_W * 0.24, CONTENT_W * 0.42, CONTENT_W * 0.34])
    ,
    "Table 10: Honest limits of the current version."
))

# ---- 10. conclusion -------------------------------------------------------
story += H1("10", "Conclusion")
story.append(P(
    "A small, readable program can still be a useful plagiarism detector. Five C++ files, plain "
    "standard containers and three string-matching algorithms are enough to index a folder, "
    "compare every pair of submissions, and print the exact copied line ranges. On the six-file "
    "test corpus the engine reaches 100% precision and recall in well under a millisecond, and "
    "all 82 automated checks pass."))
story.append(P(
    "The design is also easy to explain in a demo, because every stage maps to one familiar tool: "
    "a hash map for the index, a rolling hash for the fingerprints, a two-pointer scan for the "
    "Jaccard score, KMP for the evidence, a heap for Top-K and BFS for the clusters. Each of "
    "those choices can be explained in one sentence, which was the main goal of this version."))

# ---- 11. build & usage ----------------------------------------------------
story += H1("11", "Build &amp; Usage Quick Reference")
story.append(code_block(
    "# Compile and run with plain g++\n"
    "g++ -std=c++17 -O2 -Wall -Wextra -Isrc src/main.cpp -o plag-detect\n"
    "./plag-detect samples/students                 # interactive menu (0 to exit)\n"
    "./plag-detect samples/students --eval          # full benchmark report\n"
    "\n"
    "# Run the automated test suite\n"
    "g++ -std=c++17 -O2 -Wall -Wextra -Isrc \\\n"
    "    -DSAMPLES_DIR='\"samples/students\"' tests/test_all.cpp -o test_all\n"
    "./test_all\n"
    "\n"
    "# Or with CMake\n"
    "cmake -S . -B build && cmake --build build\n"
    "./build/plag-detect samples/students\n"
    "ctest --test-dir build --output-on-failure"))
story.append(Spacer(1, 14))

menu_rows = [
    ("1", "Load a folder and build the index", "6", "Top-K most similar pairs (heap)"),
    ("2", "Corpus statistics", "7", "Leaderboard sorted by score"),
    ("3", "Search a word (hash map)", "8", "Copied clusters (BFS)"),
    ("4", "Search a phrase (KMP)", "9", "Vocabulary and binary search"),
    ("5", "Detect plagiarism in all pairs", "10", "Full evaluation report"),
]
story.append(capped(
    make_table(["#", "Menu option", "#", "Menu option"], menu_rows,
                            [CONTENT_W * 0.06, CONTENT_W * 0.44,
                             CONTENT_W * 0.06, CONTENT_W * 0.44], center=(0, 2))
    ,
    "Table 11: The interactive menu."
))

# ---- references -----------------------------------------------------------
story.append(Spacer(1, 8))
story.append(HRFlowable(width="100%", thickness=0.8, color=GRID, spaceAfter=8))
story.append(Paragraph("References", ParagraphStyle(
    "refhead", fontName="Times-Bold", fontSize=12, leading=15, textColor=DARK,
    spaceAfter=5)))
refs = [
    "[1] D. E. Knuth, J. H. Morris and V. R. Pratt, &ldquo;Fast pattern matching in strings,&rdquo; "
    "<i>SIAM Journal on Computing</i>, 6(2), 323&ndash;350, 1977.",
    "[2] R. M. Karp and M. O. Rabin, &ldquo;Efficient randomized pattern-matching algorithms,&rdquo; "
    "<i>IBM Journal of Research and Development</i>, 31(2), 249&ndash;260, 1987.",
    "[3] A. Z. Broder, &ldquo;On the resemblance and containment of documents,&rdquo; "
    "<i>Proc. SEQUENCES &rsquo;97</i>, 21&ndash;29, 1997.",
    "[4] S. Schleimer, D. S. Wilkerson and A. Aiken, &ldquo;Winnowing: local algorithms for "
    "document fingerprinting,&rdquo; <i>ACM SIGMOD</i>, 76&ndash;85, 2003.",
    "[5] T. H. Cormen, C. E. Leiserson, R. L. Rivest and C. Stein, <i>Introduction to "
    "Algorithms</i>, 3rd ed., MIT Press, 2009.",
]
ref_style = ParagraphStyle("ref", parent=S["body"], fontSize=8.4, leading=11.6,
                           leftIndent=22, firstLineIndent=-22, spaceAfter=3.5)
for r in refs:
    story.append(Paragraph(r, ref_style))


# --------------------------------------------------------------------------
def main():
    doc = BaseDocTemplate(
        OUT, pagesize=A4,
        leftMargin=MARGIN_X, rightMargin=MARGIN_X,
        topMargin=MARGIN_TOP, bottomMargin=MARGIN_BOTTOM,
        title="Document Indexer & Plagiarism Detection Engine - Project Report",
        author="Muhammad Anas & Syed Alyan Hussain",
        subject="Data Structures (CL-2001) project report",
    )
    frame = Frame(MARGIN_X, MARGIN_BOTTOM, CONTENT_W,
                  PAGE_H - MARGIN_TOP - MARGIN_BOTTOM, id="body",
                  leftPadding=0, rightPadding=0, topPadding=0, bottomPadding=0)
    doc.addPageTemplates([PageTemplate(id="report", frames=[frame], onPage=draw_page)])
    doc.build(story)
    print("wrote", OUT)


if __name__ == "__main__":
    main()
