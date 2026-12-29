# SlowGeorge_1_2

Scheda prototipo per il line follower (pista gara 9,875 m, linea 15 mm).
Monta **Arduino Nano R4**, driver motori **TB6612FNG** e sensori **Yahboom a 8 canali**, alimentati da una **LiPo 2S** con motori N20.
È la versione di prova della scheda con ESP32-S3 (repository `ssSpeedGeorge_1_5`).

Il nome serigrafato sulla scheda è `SlowGeorge_1_3` (ultima versione salvata); i file del progetto si chiamano `SlowGeorge1_2`.

## Dati della scheda

| | |
|---|---|
| Dimensioni | 153 × 62 mm, angoli arrotondati (R3) |
| Strati | 2 (F.Cu, B.Cu) |
| Spessore | 1,2 mm |
| Rame | 1 oz (0,035 mm) |
| Piste | 0,25 mm (segnali), 0,5 mm (+5V, VIN_SD), 1,0 mm (potenza: +BATT, SW_OUT, motori) |
| Distanza minima | 0,2 mm |
| Zone | GND su F.Cu e B.Cu |
| Fori di fissaggio | 4 × 2,7 mm non metallizzati (aste dei sensori) |
| Verifiche | DRC: 0 violazioni, 0 non connessi, 0 errori sulle impronte. ERC: 0 errori, 0 avvisi |

Sotto i supporti dei motori (due rettangoli a sinistra e a destra) non c'è rame: sono aree proibite per piste, via, piazzole e zone.

## Alimentazione

```
BT1 (XT30) -> BATT_IN -> SW1 (ponticello, JST XH 2 poli) -> SW_OUT -> F1 (PTC MF-RG300) -> +BATT
+BATT -> VM del TB6612FNG, C1 1000 uF, TP1
+BATT -> D1 (Schottky) -> VIN_SD -> pin VIN del Nano
+5V (pin 5V del Nano) -> Vcc del TB6612FNG, sensori, encoder, buzzer
```

## Connettori (JST XH, 2,5 mm)

| Rif. | Etichetta | Pin 1 | Pin 2 |
|---|---|---|---|
| J1 | ENC SX | ENC_SX_A | ENC_SX_B |
| J2 | ENC DX | ENC_DX_A | ENC_DX_B |
| J3 | MOT SX | M SX A1 | M SX A2 |
| J4 | MOT DX | M DX B1 | M DX B2 |
| J5, J6 | ENC 5V | +5V | GND |
| J7 (6 poli) | SENS S3-S8 | S3, S4, S5, S6, S7, S8 (nell'ordine) | |
| J8 | SENS S2-S1 | S2 | S1 |
| J9 | SENS 5V | +5V | GND |
| SW1 | ponticello | BATT_IN | SW_OUT |

Punti di misura: TP1 `+BATT`, TP2 `GND`, TP3 `+5V`.

## Contenuto

- `KiCad/` progetto KiCad 10 (schema, PCB, librerie di impronte `Library.pretty` e `ssSpeedGeorge_1_2.pretty`)
- `GERBER/` file di produzione (Gerber X2 + foratura Excellon) e lo zip pronto per JLCPCB
- `docs/` rapporti DRC ed ERC, vista 3D, anteprima ricostruita dai Gerber

I simboli del TB6612FNG e dell'Arduino Nano R4 sono incorporati nello schema, quindi non serve una libreria di simboli esterna.

## Ordine su JLCPCB

Carica `GERBER/SlowGeorge_1_2_Gerber_JLCPCB.zip` e imposta: 2 layer, 1,2 mm, rame 1 oz, serigrafia bianca. Dimensioni 153 × 62 mm.
Nella serigrafia non c'è alcun testo da sostituire con il numero d'ordine.
