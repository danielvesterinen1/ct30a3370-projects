# CT30A3370: miniprojektit 1–3

Daniel Vesterinen

## Kääntäminen

Jokainen ohjelma käännetään omassa projektihakemistossaan C-kääntäjällä POSIX-ympäristössä (Linux tai macOS).

```sh
# project-1-reverse
gcc -Wall -Werror -o reverse reverse.c

# project-2-unix-utilities
gcc -Wall -Werror -o my-cat my-cat.c
gcc -Wall -Werror -o my-grep my-grep.c
gcc -Wall -Werror -o my-zip my-zip.c
gcc -Wall -Werror -o my-unzip my-unzip.c

# project-3-unix-shell
gcc -Wall -Werror -o wish wish.c
```

## Käyttö ja toteutus

- `reverse`: `./reverse`, `./reverse input.txt` tai `./reverse input.txt output.txt`. Rivit luetaan getline-funktiolla linkitetyn listan alkuun ja tulostetaan listan järjestyksessä. Sama syöte- ja tulostiedosto hylätään. Puuttuva loppurivinvaihto lisätään; koko syöte säilytetään muistissa.
- `my-cat`: `./my-cat tiedosto ...`. Tulostaa tiedostojen tavut järjestyksessä. Ilman tiedostoja päättyy onnistuneesti.
- `my-grep`: `./my-grep hakusana [tiedosto ...]`. Tulostaa osuman sisältävät rivit; kirjainkoko merkitsee. Ilman tiedostoja lukee stdinistä. Tyhjä hakusana osuu kaikkiin riveihin.
- `my-zip`: `./my-zip tiedosto ... > pakattu.z`. RLE-tietueessa on neljän tavun binäärinen toistomäärä ja yksi merkki. Sama jakso jatkuu tiedostorajan yli.
- `my-unzip`: `./my-unzip pakattu.z`. Purkaa tietueet stdoutiin. Pakattu muoto ei ole ZIP; toistomäärä käyttää koneen omaa tavujärjestystä.
- `wish`: `./wish` tai `./wish eräajotiedosto`. Sisäiset komennot ovat `exit`, `cd` ja `path`. Kelvollinen `exit` kutsuu heti `exit(0)`-funktiota; sen jälkeisiä saman rivin komentoja ei käynnistetä eikä seuraavaa riviä lueta. Hakupolku on aluksi `/bin`. `>` ohjaa stdoutin ja stderrin tiedostoon, `&` käynnistää rinnakkaiskomennot ennen niiden odottamista. Lainausmerkkejä, putkia, muuttujia tai jokerimerkkejä ei tueta.

Toiminta, virhetilanteet, suunnitteluratkaisut ja ajokuvat kuvataan yhteisessä projektiraportissa.
