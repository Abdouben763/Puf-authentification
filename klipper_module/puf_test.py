import hashlib
import sqlite3
import os

class PUFTest:
    def __init__(self, config):
        self.printer = config.get_printer()
        self.reactor = self.printer.get_reactor()
        self.gcode = self.printer.lookup_object('gcode')
        
        # Paramètres ZKP (Base 10)
        self.p = int("8197659161837628897467576332674633429768037313532670409981413917365024536105361", 10)
        self.q = int("102470739522970361218344704158432917872100466419158380124767673967062806701317", 10)
        self.g = int("1208925819614629174706176", 10)
        
        # Initialisation de la bdd sqlite
        db_path = os.path.expanduser("~/printer_data/puf_keys.sqlite")
        self.conn = sqlite3.connect(db_path, check_same_thread=False)
        self.cursor = self.conn.cursor()
        # Création de la table si elle n'existe pas
        self.cursor.execute('''CREATE TABLE IF NOT EXISTS mcus 
                               (mcu_id TEXT PRIMARY KEY, public_key TEXT)''')
        self.conn.commit()
        
        self.commit_str = ""
        self.response_str = ""
        self.current_auth_pk = None # Va stocker la clé publique tirée de la BDD
        
        # Enregistrement des commandes G-Code
        self.gcode.register_command('PUF_ENROLL', self.cmd_PUF_ENROLL, desc="Enregistrer une clé publique dans SQLite")
        self.gcode.register_command('PUF_AUTH', self.cmd_PUF_AUTH, desc="Authentifier une carte via SQLite")
        
        self.printer.register_event_handler("klippy:connect", self.handle_connect)
        
        self.pubkey_str = ""
        self.enroll_mcu_id = ""

    def handle_connect(self):
        self.mcu = self.printer.lookup_object('mcu')
        self.cmd_reconstruct = self._bind_cmd("puf_reconstruct")
        self.cmd_export_commit = self._bind_cmd("puf_export_commit")
        self.cmd_export_response = self._bind_cmd("puf_export_response")
        self.cmd_export_pubkey = self._bind_cmd("puf_export_pubkey")
        self.cmd_puf_enroll_c = self._bind_cmd("puf_enroll")  

        # On enregistre les réponses
        self.mcu.register_response(self.handle_commit, "zkp_commit")
        self.mcu.register_response(self.handle_response, "zkp_response")
        self.mcu.register_response(self.handle_pk_part, "pk_part")

        # On vérifie si un enrôlement était en cours avant le reboot 
        self.cursor.execute("SELECT mcu_id FROM mcus WHERE public_key='PENDING'")
        row = self.cursor.fetchone()
        if row:
            self.enroll_mcu_id = row[0]
            self.gcode.respond_info(f"Reprise de l'enrôlement automatique pour '{self.enroll_mcu_id}' après reboot...")
            # On attend 2 secondes que le MCU soit totalement stable après son reset
            self.reactor.register_timer(self.auto_resume_enroll, self.reactor.monotonic() + 2.0)

    def _bind_cmd(self, name):
        """Tente de lier une commande sans faire planter Klipper si elle manque"""
        try:
            return self.mcu.lookup_command(name)
        except Exception:
            self.gcode.respond_info(f" Info : La commande MCU '{name}' n'est pas dans ce firmware.")
            return None

    def handle_commit(self, params):
        data = params['data']
        if isinstance(data, bytes): data = data.decode('utf-8')
        self.commit_str += data

    def handle_response(self, params):
        data = params['data']
        if isinstance(data, bytes): data = data.decode('utf-8')
        self.response_str += data

    def handle_pk_part(self, params):
        data = params['data']
        if isinstance(data, bytes): 
            data = data.decode('utf-8')
        self.pubkey_str += data

    def _to_unsigned_bin(self, val: int) -> bytes:
        if val == 0: return b''
        size = (val.bit_length() + 7) // 8
        return val.to_bytes(size, byteorder='big')

    # Etape 1 : Sauvegarde en bdd
    def auto_resume_enroll(self, eventtime):
        self.pubkey_str = ""
        if self.cmd_export_pubkey:
            self.cmd_export_pubkey.send()
            self.reactor.register_timer(self.save_enrollment_task, self.reactor.monotonic() + 1.5)
        return self.reactor.NEVER
    
    def cmd_PUF_ENROLL(self, gcmd):
        mcu_id = gcmd.get('MCU_ID', None)
        if not mcu_id:
            self.gcode.respond_info("Usage: PUF_ENROLL MCU_ID=<nom>")
            return

        # 1. On pose le drapeau en BDD
        self.cursor.execute("REPLACE INTO mcus (mcu_id, public_key) VALUES (?, 'PENDING')", (mcu_id,))
        self.conn.commit()

        # 2. On lance l'enrôlement physique
        if self.cmd_puf_enroll_c:
            self.gcode.respond_info(f"Gravure Flash en cours sur '{mcu_id}'... Reboot imminent.")
            self.cmd_puf_enroll_c.send()
            
            # 3. On force le redémarrage de Klipper pour synchroniser après le shutdown du MCU
            # On laisse 0.5s pour que la commande C parte bien
            self.reactor.register_timer(self.force_restart, self.reactor.monotonic() + 0.5)
        else:
            self.gcode.respond_info("Commande 'puf_enroll' introuvable dans ce firmware.")

    def request_pubkey_after_enroll(self, eventtime):
        self.gcode.respond_info("2. Enrôlement physique fini. Lecture de la Flash...")
        self.cmd_export_pubkey.send()
        
        # On attend 1.5s pour la réception USB avant de sauvegarder en BDD
        self.reactor.register_timer(self.save_enrollment_task, self.reactor.monotonic() + 1.5)
        return self.reactor.NEVER

    def force_restart(self, eventtime):
        self.printer.request_exit("firmware_restart")
        return self.reactor.NEVER

    def save_enrollment_task(self, eventtime):
        if not self.pubkey_str:
            self.gcode.respond_info("ERREUR: La Flash semble vide ou le MCU n'a pas répondu.")
            return self.reactor.NEVER

        # Sauvegarde en SQLite
        self.cursor.execute("REPLACE INTO mcus (mcu_id, public_key) VALUES (?, ?)", (self.enroll_mcu_id, self.pubkey_str))
        self.conn.commit()
        
        self.gcode.respond_info(f"💾 SUCCÈS : BDD mise à jour pour '{self.enroll_mcu_id}' !")
        self.gcode.respond_info(f"🔑 Clé Publique extraite : {self.pubkey_str[:16]}... (Taille totale: {len(self.pubkey_str)})")
        
        return self.reactor.NEVER

    # Etape 2 : Lecture en bdd
    def cmd_PUF_AUTH(self, gcmd):
        if self.cmd_reconstruct is None:
            self.gcode.respond_info("❌ ERREUR : Ce firmware ne supporte pas l'Authentification.")
            return
        mcu_id = gcmd.get('MCU_ID', None)
        
        if not mcu_id:
            self.gcode.respond_info("❌ Usage: PUF_AUTH MCU_ID=<nom>")
            return
            
        # Requête SQLite pour trouver la clé de cette carte
        self.cursor.execute("SELECT public_key FROM mcus WHERE mcu_id=?", (mcu_id,))
        row = self.cursor.fetchone()
        
        if not row:
            self.gcode.respond_info(f"🚫 ERREUR: La carte '{mcu_id}' est introuvable dans la base de données SQLite.")
            return
            
        # La carte existe, on charge sa clé publique
        self.current_auth_pk = row[0]
        self.gcode.respond_info(f"🔍 Identité '{mcu_id}' trouvée en BDD. Chargement de la PUF...")
        
        self.commit_str = ""
        self.response_str = ""
        self.cmd_reconstruct.send()
        
        self.reactor.register_timer(self.request_commit_task, self.reactor.monotonic() + 6.0)

    def request_commit_task(self, eventtime):
        self.cmd_export_commit.send()
        self.reactor.register_timer(self.request_response_task, self.reactor.monotonic() + 1.0)
        return self.reactor.NEVER

    def request_response_task(self, eventtime):
        self.cmd_export_response.send()
        self.reactor.register_timer(self.verify_task, self.reactor.monotonic() + 1.0)
        return self.reactor.NEVER

    # Etape 3 : résultat
    def verify_task(self, eventtime):
        try:
            public_key = int(self.current_auth_pk, 16)
            commit = int(self.commit_str, 10)
            response = int(self.response_str, 10)
        except ValueError:
            self.gcode.respond_info("❌ ERREUR: Le MCU n'a pas répondu proprement.")
            return self.reactor.NEVER

        g_bin = self._to_unsigned_bin(self.g)
        q_bin = self._to_unsigned_bin(self.q)
        pk_bin = self._to_unsigned_bin(public_key)
        commit_bin = self._to_unsigned_bin(commit)

        h = hashlib.sha256()
        h.update(g_bin)
        h.update(q_bin)
        h.update(pk_bin)
        h.update(commit_bin)
        challenge = int.from_bytes(h.digest(), byteorder='big') % self.q

        left_side = pow(self.g, response, self.p)
        pk_pow_c = pow(public_key, challenge, self.p)
        right_side = (commit * pk_pow_c) % self.p

        if left_side == right_side:
            self.gcode.respond_info(f"✅ DÉVERROUILLÉ : Preuve valide pour la carte ! ({left_side} == {right_side})")
        else:
            self.gcode.respond_info("❌ ACCÈS REFUSÉ : Usurpation matérielle détectée ! Les calculs ne correspondent pas.")
            
        return self.reactor.NEVER

def load_config(config):
    return PUFTest(config)
