"""Build functional command metadata from GW Instek manual 82PT-90000EH1.

This is an independently written index, not a reproduction of the manual.
Run: python tools/build_catalog.py
"""
import json
from pathlib import Path

entries = []
def add(command, category, params="—", modes="MANU / AUTO", response="Aucune réponse au réglage", page=124,
        query=True, setting=True, index="", support="documented", note="", example=""):
    entries.append(dict(command=command, syntax=command + (" {value}" if setting and params!="—" else ""),
        querySyntax=command+"?" if query else "", category=category, parameters=params, index=index,
        modes=modes, response=response, page=page, query=query, setting=setting,
        support=support, compatibility=("Documenté pour GPT-9803 ; à vérifier sur le firmware identifié" if support=="documented" else "NON COMPATIBLE GPT-9803"),
        note=note, example=example))

add("*IDN","Identification",response="Modèle, numéro de série, firmware",page=164,setting=False)
add("FUNC:TEST","Exécution","ON | OFF",response="TEST ON | TEST OFF",page=132,
    note="ON démarre le programme sélectionné ou avance depuis HOLD. Réservé aux boutons du contrôleur ; OFF n’est pas un verdict.",example="ON")
add("MEAS","Mesures",modes="MANU",response="Fonction, statut/verdict, tension, courant/résistance, T=temps ou R=temps",page=133,setting=False)
add("MEAS{n}","Mesures",modes="AUTO",response="Même format que MEAS? ; TEST, VIEW, PASS, FAIL ; unités explicites",page=133,setting=False,index="1–16 : numéro d’étape, pas de programme")
add("MAIN:FUNC","Programme","MANU | AUTO",response="MANU MODE | AUTO MODE",page=134,example="AUTO")
add("*SRE","Exécution",modes="AUTO",response="Entier 00–16 : étape courante",page=163,setting=False,
    note="Sémantique propre au GPT ; ce n’est pas le registre SRE IEEE habituel. Vérifier disponibilité sur le firmware.")
for cmd,params,response,page,ex in [
    ("LCD:CONT","Entier 1–8","Entier 1–8",127,"5"),
    ("LCD:BRIG","1 | 2","1 | 2",127,"2"),
    ("BUZZ:PSOUND","ON | OFF","ON | OFF",128,"ON"),
    ("BUZZ:FSOUND","ON | OFF","ON | OFF",128,"ON"),
    ("BUZZ:PTIM","0.2–999.9 s","Durée en secondes",128,"1.0"),
    ("BUZZ:FTIM","0.2–999.9 s","Durée en secondes",129,"1.0"),
    ("CONT:IRUN","ON | OFF","ON = affichage GΩ fixe ; OFF = MΩ/GΩ",131,"OFF")]:
    add("SYST:"+cmd,"Système",params,response=response,page=page,example=ex)
add("SYST:ERR","Diagnostic",response="Code décimal, description ; 0,No Error si aucun défaut",page=129,setting=False)
add("SYST:GPIB:VERS","Diagnostic",response="GPIB,Vx.xx ou No GPIB connected",page=130,setting=False,note="Carte GPIB optionnelle ; requête possible via USB / RS-232.")
add("SYST:CONT:INT","Diagnostic",response="ON | OFF : fonction interlock",page=131,setting=False)
add("INT:PIN","Diagnostic",response="PIN ON | PIN OFF : état physique du contact",page=165,setting=False)
add("*CLS","Diagnostic",page=164,query=False,note="Efface les registres internes ; aucune garantie documentée de remise à zéro des résultats MEAS.")
add("*RMTOFF","Diagnostic",page=165,query=False,note="Quitte le mode de commande à distance.")
add("MANU:STEP","Programme","Entier 0–100",modes="MANU",response="Numéro MANU sélectionné",page=136,example="1")
for mode,page in [("MANU",136),("AUTO",161)]:
    add(mode+":NAME","Programme","1–10 caractères [A-Za-z][A-Za-z0-9_]*",modes=mode,response="Nom du programme",page=page,example="Essai_1")
add("MANU:INIT","Configuration","—","MANU",page=136,query=False,note="Recharge les valeurs par défaut de la fonction actuelle.")
add("MANU:RTIM","Configuration","0.1–999.9 s","MANU ACW / DCW / IR","Temps de rampe en secondes",137,
    note="ACW GPT-98xx : rampe + durée < 240 s si HI SET > 30 mA.",example="0.5")
add("MANU:EDIT:MODE","Configuration","ACW | DCW | IR","MANU","Fonction sélectionnée",137,
    note="GB est exclu du GPT-9803.",example="ACW")
for mode,items in {
    "ACW":[("VOLT","0.050–5.000 kV",138,"1.000"), ("CHIS","0.001–42.0 mA",139,"1.000"),
           ("CLOS","0.000–41.9 mA ; strictement < HI SET, même gamme",139,"0.000"),
           ("TTIM","0.5–999.9 s ; OFF uniquement MANU 000",140,"1.0"),
           ("FREQ","50 | 60 Hz",141,"50"),("REF","0.000–41.9 mA ; < HI SET, même gamme",141,"0.000"),
           ("ARCC","1.000–80.0 mA ; ARC actif, même gamme, ≤ 2 × HI SET",142,"2.000")],
    "DCW":[("VOLT","0.050–6.100 kV documentés ; spécification nominale 6.000 kV",142,"1.000"),
           ("CHIS","0.001–11.0 mA ; V × HI SET ≤ 50 W",143,"1.000"),
           ("CLOS","0.000–10.9 mA ; strictement < HI SET, même gamme",143,"0.000"),
           ("TTIM","0.5–999.9 s ; OFF uniquement MANU 000",144,"1.0"),
           ("REF","0.000–10.9 mA ; < HI SET, même gamme",145,"0.000"),
           ("ARCC","1.000–20.00 mA ; ARC actif, même gamme, ≤ 2 × HI SET",145,"2.000")],
    "IR":[("VOLT","0.05–1.00 kV par pas de 0.05 ; 0.125 exclu du GPT-9803",146,"0.500"),
          ("RHIS","Entier 2–9999 MΩ | NULL (infini)",146,"NULL"),
          ("RLOS","Entier 1–9999 MΩ ; strictement < HI SET",147,"1"),
          ("TTIM","1.0–999.9 s",147,"1.0"),("REF","Entier 0–9999 MΩ ; < HI SET",148,"0")]
}.items():
    for cmd,params,page,ex in items:
        note=""
        if mode=="DCW" and cmd=="VOLT": note="Écart entre plage de programmation et spécifications : rester ≤ 6.000 kV avant qualification sur banc. Puissance ≤ 50 W."
        if mode=="ACW" and cmd=="ARCC": note="L’exemple 0.04 du manuel contredit sa plage 1–80 ; utiliser la plage et vérifier au banc."
        if mode=="ACW" and cmd=="TTIM": note="Rampe + durée < 240 s si HI SET > 30 mA."
        add(f"MANU:{mode}:{cmd}","Configuration",params,"MANU "+mode,"Valeur réglée, unité selon paramètre",page,note=note,example=ex)
for cmd,params,page,modes,note,ex in [
    ("ARCM","OFF | ON_CONT | ON_STOP",151,"MANU ACW / DCW","Détection d’arc.","OFF"),
    ("PASS","ON | OFF",152,"MANU utilisé en AUTO","Arrêt HOLD après PASS.","OFF"),
    ("FAIL","CONT | HOLD | STOP",152,"MANU utilisé en AUTO","Comportement après FAIL.","STOP"),
    ("MAXH","ON | OFF",152,"MANU","Retient la valeur maximale ; à considérer pour la qualification de tension.","OFF"),
    ("GROUNDMODE","ON | OFF",153,"MANU ACW / DCW","Ne peut pas être activé en IR.","OFF")]:
    add("MANU:UTIL:"+cmd,"Configuration",params,modes,"État réglé",page,note=note,example=ex)
add("MANU{n}:EDIT:SHOW","Programme",modes="MANU / AUTO",response="Fonction, tension, HI, LO, rampe, durée",page=153,setting=False,index="0–100 : numéro MANU")
add("AUTO:STEP","Séquences","Entier 1–100","AUTO","Numéro du programme AUTO",158,example="3")
add("AUTO{n}:PAGE:SHOW","Séquences",modes="AUTO",response="16 entrées étape:MANU ; * = étape ignorée ; réponse multilignes possible",page=159,setting=False,index="1–100 : numéro du programme AUTO")
for cmd,params,page,ex in [("MOVE","source,destination : entiers 1–16",159,"1,2"),("SWAP","source,destination : entiers 1–16",160,"1,2"),
                            ("SKIP","étape 1–16,ON | OFF",160,"1,OFF"),("DEL","étape : entier 1–16",161,"1")]:
    add("AUTO:PAGE:"+cmd,"Séquences",params,"AUTO",page=page,query=False,example=ex)
add("AUTO:EDIT:ADD","Séquences","Numéro MANU : entier 1–100","AUTO",page=162,query=False,note="Ajoute à la fin de la séquence ; maximum 16 étapes.",example="1")
add("TEST:RET","Diagnostic","ON | OFF",response="ON | OFF ; si ON, événement asynchrone OK à l’arrêt",page=162,example="OFF")
# Include excluded families so model-specific commands cannot be mistaken for supported ones.
for cmd,params,page in [("CURR","3.00–32.00 A",148),("RHIS","0.1–650.0 mΩ",149),("RLOS","0.0–649.9 mΩ",149),
                         ("TTIM","0.5–999.9 s",149),("FREQ","50 | 60",150),("REF","0.0–650.0 mΩ",150),("ZEROCHECK","ON | OFF",151)]:
    add("MANU:GB:"+cmd,"Hors modèle",params,"GPT-9804 / GPT-9904 uniquement","Valeur réglée",page,support="unsupported",note="Fonction GB absente du GPT-9803.")
for cmd,params,page,query,setting,index,response in [
    ("SWEEP:DATA:STAT","—",154,True,False,"","Mode, consignes, nombre de points"),
    ("SWEEP{n}:DATA:SHOW","—",155,True,False,"0 = tous ; 1–190 = point","Données de courbe, END si n=0"),
    ("SWEEP:GRAP:SHOW","ON | OFF",156,True,True,"","ON | OFF"),
    ("SWEEP:GRAP:LINE","Entier 0–3",156,True,True,"","0–3"),
    ("SWEEP:STAR:TIME","0.1–1999.8 s",157,True,True,"","Temps")]:
    add(cmd,"Hors modèle",params,"GPT-99xx / GPT-99xxA",response,page,query,setting,index,"unsupported",
        note="SWEEP réservé aux GPT-9900 ; ne pas utiliser pour prétendre mesurer sur GPT-9803.")

root=Path(__file__).resolve().parents[1]
(root/"data").mkdir(exist_ok=True)
(root/"data/commands.json").write_text(json.dumps(dict(schemaVersion=1,model="GPT-9803",manual="82PT-90000EH1",revision="EH1",firmwareQualification="Per-device bench validation required; no version whitelist supplied by manufacturer",source="https://www.gwinstek.com/en-US/products/downloadSeriesDownNew/10505/793",commands=entries),ensure_ascii=False,indent=2)+"\n",encoding="utf-8")
print(f"{len(entries)} command families ({sum(x['support']=='documented' for x in entries)} GPT-9803, {sum(x['support']=='unsupported' for x in entries)} excluded)")
