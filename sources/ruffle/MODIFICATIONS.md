# Ruffle — version modifiée pour la HP Enhanced Collection

Ruffle (https://ruffle.rs, https://github.com/ruffle-rs/ruffle) est distribué sous double licence MIT / Apache 2.0
(voir LICENSE.md, LICENSE_MIT, LICENSE_APACHE). Cette copie est une version MODIFIÉE (Apache 2.0, §4 b).

- Base : étiquette `nightly-2026-11-22`, commit 11e5b0be473d2a4adad1c6202ccf03ecb8093679.
- Construite sans l'option `jpegxr` (images JPEG XR, Flash 11 et suivants : absentes des DVD de 2002-2007).

## Fichiers modifiés

### core/src/display_object/edit_text.rs — test de clic d'un champ de texte (2026-11-22)

Ruffle testait le clic sur un champ de texte avec la boîte englobante (droite) de ce champ dans la scène. Pour un champ
tourné ou incliné, cette boîte déborde du champ et vole la souris aux objets voisins. Flash Player teste le vrai
rectangle du champ, dans son propre repère.

Correction : `EditText` reçoit son propre `hit_test_shape`, qui garde le pré-test de la boîte englobante puis ramène le
point dans le repère du champ et teste son rectangle (même schéma que `graphic.rs` et `text.rs`).

Cas d'origine : DVD bonus de « Harry Potter à l'école des sorciers », Choixpeau magique (`hp_sortinghat.swf`) : le champ
du nom, incliné de 7,5°, recouvrait par sa boîte englobante le bouton « Valider » posé à côté, qui ne répondait plus
qu'au clavier.
