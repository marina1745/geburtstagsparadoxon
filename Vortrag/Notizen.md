## **Notizen zur Präsentation "Geburtstagsparadoxon"**

Dies sind die Notizen zur Präsentation zum Thema "Geburtstagsparadoxon". Wir sind Team 121, bestehend aus Jonathan Bucher, Nicolas Teofilovic und Marina Weber.

### Einleitung

Vorgestellt von Marina Weber

Das Geburtstagsparadoxon ist ein sehr bekanntes Problem in der theoretischen Informatik. Es geht darum, herauszufinden, wie viele Leute sich in einem Raum befinden müssen, damit die Wahrscheinlichkeit min. 50% beträgt, dass zwei Personen am gleichen Tag Geburtstag haben Für 365 Tage im Jahr sind das ca. 23 Personen. Dies ist zwar kein Paradoxon im eigentlichen Sinne, jedoch ist das Ergebnis für die meisten Menschen sehr unintuitiv, weshalb es trotzdem Paradoxon genannt wird.

### Aufgabenstellung

vorgestellt von Marina Weber

Die Aufgabenstellung bestand darin, ein Programm zu implementieren, welches berechnet, t,wie viele Leute k sich in einem Raum befinden müssen, damit sich zu einer gewissen Wahrscheinlichkeit p min. 2 Leute ein Element aus einer Grundmenge M mit n Elementen teilen.

Die Formel dafür lautet:
$$
k \geq \frac{1+\sqrt{1-8 \cdot n \cdot ln(1-p)}}{2}
$$

**Schwierigkeiten während der Projektphase**

- Quadratwurzel & natürlichen Logarithmus möglichst effektiv berechnen, sodass...

  - unser Programm performanter als diverse Vergleichsimplementierungen in C sind, die für die Quadratwurzel und den natürlichen Logarithmus auf die GNU C Standard Library verwenden
  - Eine angemessene Genauigkeit beibehalten, sodass unser Ergebnis nicht zu weit von den Berechnungen mit GNU C Standard Library abweichen

  

### Implementierungen mathematischer Formeln der GNU C Standard Library

vorgestellt von Marina Weber

**Implementierung der Quadratwurzel**

- falls vorhanden, verwendet die GNU C Standard Library für die Quadratwurzel built-in Funktionen, die Assemblerbefehle verwenden
- ansonsten:
  - mithilfe des Newtonverfahrens Annäherung an $ \frac{1}{\sqrt{x}} $ (x = Zahl, von der wir die Wurzel wissen wollen)
  - für Startwert
    - die höchstwertigsten 8 Bits der Mantisse in einer Lookup-Tabelle nachschlagen
    - mithilfe von Bitmanipulationen, die Bitmuster ausnutzen, die beim Wurzelziehen im Exponenten bei IEEE 754 Darstellung entstehen, den neuen Exponenten berechnen
  - anschließend eine Iteration des Newtonverfahrens durchführen
  - Endergebnis mit x multiplizieren

**Implementierung des natürlichen Logarithmus**

- Funktionsprinzip

  - Für jede Zahl 0 < x < $ \infty $ gilt:

    $$
    x = 2^k \cdot z \\
    \ln (x) = k \cdot \ln (2) +ln (c) +\ln \left(\frac{z}{c} \right)
    $$
    
  - dabei befindet sich z im Intervall $[0.6875, 1.375] $

  - Dieses Intervall wird in weitere n Subintervalle eingeteilt, und c ist dann immer eine Zahl, die sich sehr nahe der Mitte des Intervalls befindet, in welches z fällt

  - $k \cdot ln(2)$ lässt sich sehr einfach berechnen, da $ \ln{(2)} $ eine Konstante ist

  - $\ln{(c)} $ wird in einer Lookup-Tabelle nachgeschlagen

  - $\ln \left(\frac{z}{c} \right) $ wird mithilfe einer Polynomapproximation berechnet

  - Werte für x, die sehr nahe der 1 sind, werden getrennt behandelt (verwenden eine andere Polynomapproximation), da sonst das Ergebnis zu ungenau wäre

### Iterative Verfahren

**Berechnung der Quadratwurzel**

vorgestellt von Nicolas Teofilovic

**Das Heron-Verfahren**

- Alternative zu sqrtss, da dieser Assemblerbefehl nicht für die Aufgabenstellung erlaubt ist
- Startwert: $ x_{0} = \frac{a + 1}{2} $

- nächstes Element der Folge:  $x_{i+1} = \frac{1}{2} \cdot (x_{i} + \frac{a}{x_{i}})$
- Die Genauigkeit nimmt mit größeren Werten für a ab
  - Mehr Iterationen für größere a notwendig, um angemessene Genauigkeit zu erhalten

#### Berechnung des natürlichen Logarithmus

vorgestellt von Nicolas Teofilovic

**Die Taylorreihe**

- Mathematische Formel:  $ ln(x) = \sum_{n = 1}^\infty (-1)^{(n+1)} \cdot \frac{(x - 1)^n} {n}$ für $ x \in ]0, 2] $

- Konvergiert mit steigender Iterationszahl gegen den tatsächlichen Wert von $\ln{(x)}$
- Wenn $x \rightarrow 0$ geht, werden ähnlich wie beim Heron-Verfahren mehr Iterationen notwendig, um eine angemessene Genauigkeit zu erhalten
- Es wäre also rein theoretisch notwendig, abhängig vom x-Wert unterschiedlich viele Iterationen durchzuführen. Für x < 0.2 reichen jedoch selbst 15 Iterationen nicht aus, aber mehr Iterationen bedeuten Performanzverlust

## Lösungsansatz unserer finalen Implementierung

vorgestellt von Nicolas Teofilovic

**Probleme mit Folgen- und Reihendarstellungen**

-  iterative Verfahren sind nicht performant, insbesondere wenn man Divisionen benötigt
- Genauigkeit: Die Genauigkeit nach x Iterationen ist sehr stark vom Eingabewert abhängig
  - Daher ist es nicht möglich, feste Anzahl von Iterationen festzulegen

Folge: Nach weiteren Implementationsvarianten der Taylorreihe mit SIMD haben wir uns komplett gegen iterative Reihendarstellungen entschieden.

### Lookup-Tabellen

vorgestellt von Jonathan Bucher

Für unsere finale Implementierung haben wir uns für die Verwendung von Lookup-Tabellen entschieden. Diese beinhalten im Voraus berechnete Werte, die man einfach nachschlagen kann.

Vorteile von Lookup-Tabellen

- sehr performant

Nachteile

-  benötigen Speicher
- nur bedingte Genauigkeit; umso genauer, umso höher der Speicherverbrauch

**Voraussetzungen**

Für Lookup-Tabellen ist es vorteilhaft, einen möglichst kleinen Definitionsbereich für die Funktion zu haben, für die eine Lookup-Tabelle erstellt wird. Auch sollte die Wertemenge idealerweise möglichst klein und die Steigung möglichst flach sein, da dadurch keine zu großen Sprünge entstehen.

Da diese Voraussetzungen weder vom natürlichen Logarithmus noch von der Quadratwurzel erfüllt sind, reichen Lookup-Tabellen für die Darstellung nicht aus.

### Berechnung der natürlichen Logarithmus

vorgestellt von Jonathan Bucher

Für unseren Ansatz verwenden wir die Tatsache, dass eine beliebige Gleitkommazahl (im IEEE 754 Standard) x wie folgt dargestellt werden kann: $x = v \cdot 2^e \cdot m$, wobei e für den Exponenten steht.

Des Weiteren gilt für unsere Implementation:

- $v = 1 $, da wir nur für Werte [0, 1[ den natürlichen Logarithmus berechnen
- $\{e \in \mathbb{Z}| -126 \le e \le 127\}$ da dies der Wertebereich ist, den der Exponent bei Single-Precision Gleitkommazahlen annehmen kann. Dabei gilt: 
  - Dies gilt natürlich nur, wenn man besondere Zahlen wie NaN ausschließt 
  - Auch wird 0 ausgeschlossen, da dafür der natürliche Logarithmus nicht definiert ist
- $ m \in [1, 2[ $

Durch diese Aufteilung lässt sich der natürliche Logarithmus von x wie folgt berechnen: 

$ \ln{(x)} = e \cdot \ln{(2)} + ln{(m)}$

Somit haben wir einen Weg gefunden, den Definitions- und Wertebereich für den natürlichen Logarithmus soweit einzuschränken, dass wir Lookup-Tabellen verwenden können: 

Eine für $e \cdot \ln{(2)}$ und eine für die Mantisse $m$. Für die Mantisse $m$ haben wir eine Schrittweite von 0.002 verwendet, für den Exponenten $e$ bietet sich die Schrittweite 1 an, da er ja eine Ganze Zahl ist. Auch enthält die Lookup-Tabelle für $e \cdot \ln{(2)}$ nur Werte für $e \le 0$, da der natürliche Logarithmus von uns nie für Werte größer 1 berechnet wird.

### Berechnung der Quadratwurzel

vorgestellt von Jonathan Bucher

Der Ansatz für die Berechnung der Quadratwurzel ist fast ident zum Ansatz für den natürlichen Logarithmus: Wir verwenden wieder die Tatsache, dass für eine beliebige Gleitkommazahl (im IEEE 754 Standard) x gilt:

$x = v \cdot 2^e \cdot m$

Die Wertebereiche für die Variablen sind ident zu denen für den natürlichen Logarithmus. Somit lässt sich die Wurzel wie folgt berechnen:

$ \sqrt{x} = \sqrt{2^e} \cdot \sqrt{m} $

Wieder verwenden wir zwei Lookup-Tabellen, eine für $ \sqrt{2^e}$, eine für $\sqrt{m}$. Wir haben für beide wieder die gleiche Schrittweise verwendet. Die Lookup-Tabelle für $ \sqrt{2^e}$ enthält nur Werte für $e \ge 0 $, da der Term unter der Wurzel bei unseren Berechnungen stets mindestens 1 beträgt.

### Genauigkeit

Der große Nachteil unserer Implementation liegt darin, dass unsere Werte stufenweise ansteigen. Die Größe der stufenförmigen Sprünge ist von der Größe der Lookup-Tabellen abhängig: Umso mehr Werte die Lookup-Tabellen enthalten, umso kleiner werden die Stufen und umso genauer wird das Ergebnis.

Bei unseren gewählten Größen für unsere Lookup-Tabellen ist in den meisten Fällen jedoch der relative Fehler sehr gering. Bei sehr großen Werten für n ist die Abweichung zwar relativ hoch, prozentual gesehen jedoch bleibt sie gering. Nur, wenn p sehr nahe 0 ist (ca. 0.001 und kleiner), wird die relative Abweichung größer und erreicht über 1%.

### Performanzanalyse

vorgestellt von Marina Weber

Die verglichenen fünf Funktionen der ersten Grafik sind:

- ASM, die erste Säule, ist unsere finale Implementierung
- C, die zweite Funktion, ist rein in C implementiert und verwendet die math-Funktionen der GNU C Standard Library
- ASM_SQRTSS: ist unsere Implementation, aber unsere Quadratwurzelberechnung wurde mit dem Assemblerbefehl sqrtss augetauscht
- C with lookups: ist essentiell die gleiche Funktion wie unser finaler Lösungsansatz ASM, wurde aber in C anstatt in Assembler geschrieben
- C with lookups for log only: ist ebenfalls komplett in C geschrieben. Für den Logarithmus verwendet sie unseren finalen Lösungsansatz mit Lookup-Tabellen, die Quadratwurzel verwendet jedoch die sqrtf Funktion der GNU C Standard Library

Wie wir sehen können, ist unsere Lösung schneller als alle Implementationsvarianten in C. nur die ASM_sqrtss ist schneller, was zu erwarten ist, da sqrtss beispielsweise eine minimale Latenzzeit  von 19 Taktzyklen in der  AMD K7 Architektur benötigt, wir jedoch mehrere Operationen in unsere Quadratwurzelberechnung benutzen, die insgesamt eine größere Latenz haben. 

Dass unser Ansatz so langsam in C ist, liegt daran, dass sich unsere Lösung in C nicht 1:1 umsetzen lässt, da es für manche Assemblerbefehle wie zum Beispiel cvtss2si keine äquivalente Funktion in C gibt. Dadurch entsteht ein Overhead, wenn man die Funktion in C nachstellen will. 

**Analyse mit perf**

- sqrt_asm benötigt länger als log_asm und birthday_num_asm
- Bei allen drei Funktionen: Konvertierung zwischen Gleitkommazahlen und Ganzzahlen, Zugriff auf die Lookup-Tabellen und andere konstante Werte dauern am längsten
-  Zugriffe auf Lookup-Tabelle lässt sich schlecht cachen, da zu lesender Wert von der Eingabe des Benutzers abhängt 
- Konvertierungen für unseren Ansatz unvermeidlich da wir diverse Bitmanipulationen in den General-Purpose-Registern auf ganzzahligen Werten durchführen müssen, die jedoch am Ende als Gleitkommazahl zurückgegeben werden

### Vergleich mit den anderen Ansätzen

vorgestellt von Nicolas Teofilovic

**Infos zur Grafik**

- Vergleiche von Dauer für jeweils 10 Millionen Ausführungen pro Funktion
- Für iterative Verfahren: jeweils 5 Iterationen pro Ausführung
- Für die Wurzelberechnungen wurde jeweils die Wurzel aus 1 Millionen gezogen, wobei nur für die Berechnung von sqrt_digit_by_digit die Größe einer Zahl eine Rolle spielt
- Die Logarithmusfunktionen haben jeweils den natürlichen Logarithmus von 0.5 berechnet

**Erklärung zu den Funktionen**

- sqrt_asm / log_asm: Die Funktionen, die wir in unserer finalen Implementierung verwendet haben
- log_asm_taylor: Die Implementierung der Annäherung an den natürlichen Logarithmus mittels der Taylorreihe
- log_asm_simd: Da die Taylorreihe sehr langsam ist, haben wir eine SIMD Variante dafür entwickelt, welche schneller ist, als unsere ursprüngliche Implementierung der Taylorreihe. Sie ist jedoch noch immer langsamer und ungenauer als log_asm
- log_asm_simd_5iter: Diese Funktion ist eine Abwandlung von log_asm_simd, bei der stets 5 Iterationen ausgeführt werden, wodurch man Optimierungen für die Performanz vornehmen kann. Auch sie ist noch immer langsamer und ungenauer als log_asm
- sqrt_digit_by_digit: Eine Implementierung, die wir eingebaut haben, da sie eine Genauigkeit von 100% erreichen kann, da jede einmal berechnete Stelle korrekt ist und sich nicht mehr verändern kann. Da sie aber nur 1 Stelle auf einmal berechnen kann, ist sie sehr langsam. Auch hängt ihre Dauer von der Größe der Zahl ab, von der die Wurzel berechnet werden soll.
- sqrt_asm_heron: Dies ist unsere ursprüngliche Implementation für das Heron-Verfahren. Sie ist sehr langsam, da sie mehrere Iterationen benötigt, in denen auch Divisionen durchgeführt werden müssen. Sogar sqrt_digit_by_digit ist für kleinere Zahlen dadurch effizienter.

Bei dem Vergleich dieser Funktionen sieht man, dass unsere Ansätze, welche Lookup-Tabellen verwenden, mit Abstand am performantesten sind. Auch sind sie für große Werte unter der Quadratwurzel bzw. für Werte von p gegen 1 weitaus genauer. Dies gilt natürlich nur, wenn man von sqrt_digit_by_digit absieht, welche kein erlaubtes Verfahren für unsere Aufgabenstellung ist, da es keine Folgendarstellung oder Lookup-Tabellen verwendet.