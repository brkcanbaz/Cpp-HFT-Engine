import socket
import time
import random
import struct


def run_hft_bot():
    try:
        s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        print("Baglanti kuruluyor...")
        s.connect(("localhost", 9090))  # 1 KERE BAGLAN
        print("Baglandi! Emirler gonderiliyor...")

        start_time = time.time()

        # 10.000 EMIR GONDERELIM (Limitleri zorlayalim)
        # Persistent connection oldugu icin cok daha hizli olacak
        for i in range(10000):
            tip_id = random.choice([0, 1])
            fiyat = random.randint(10, 20)
            adet = random.randint(1, 50)

            # Paketle ve Gonder (Stream)
            binary_data = struct.pack("=idi", tip_id, float(fiyat), adet)
            s.send(binary_data)

            # Cevap BEKLEMIYORUZ (Fire and Forget)
            # HFT'de genelde UDP kullanilir ama TCP'de hiz icin ack beklenmez bu testte.

        end_time = time.time()
        print(f"--- 10.000 EMIR TAMAMLANDI ---")
        print(f"Sure: {end_time - start_time:.4f} saniye")

        s.close()

    except ConnectionRefusedError:
        print("HATA: Server kapali!")


run_hft_bot()
