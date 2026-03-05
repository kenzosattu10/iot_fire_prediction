import joblib
import pandas as pd
from flask import Flask, request, jsonify
import requests # Library untuk kirim pesan ke internet
import time

# --- KONFIGURASI TELEGRAM  ---
TELEGRAM_TOKEN = "8555034716:AAHAgRWHC7q1ouULepz9G8XM7" #
TELEGRAM_CHAT_ID = "1162482932" #
# Variabel agar tidak spam notifikasi
status_terakhir = "Aman"

app = Flask(__name__)

# -- notif TELEGRAM ---
def kirim_notifikasi(pesan):
    try:
        url = f"https://api.telegram.org/bot{TELEGRAM_TOKEN}/sendMessage"
        data = {"chat_id": TELEGRAM_CHAT_ID, "text": pesan}
        # Kirim request ke server Telegram
        requests.post(url, data=data)
        print(f" >> Pesan Telegram dikirim: {pesan}", flush=True)
    except Exception as e:
        print(f" >> Gagal kirim Telegram: {e}", flush=True)

# --- MUAT MODEL ---
print("Memuat model AI...", flush=True)
try:
    model = joblib.load('model_rf_kebakaran.joblib')
    print("SUKSES: Model berhasil dimuat!", flush=True)
except FileNotFoundError:
    print("ERROR: File model tidak ditemukan.")
    exit()

features = ['suhu', 'kelembapan', 'mq2_asap', 'ir_api']
target_names = ['Aman', 'Siaga', 'Bahaya']

@app.route('/predict', methods=['POST'])
def predict():
    global status_terakhir
    try:
        data = request.json
        
        # Buat dataframe input
        input_data = pd.DataFrame({
            'suhu': [data['suhu']],
            'kelembapan': [data['kelembapan']],
            'mq2_asap': [data['mq2_asap']],
            'ir_api': [data['ir_api']]
        }, columns=features)

        # Prediksi
        hasil = model.predict(input_data)[0]
        label = target_names[int(hasil)]

        print(f"[STATUS] {label} | Data: {data}", flush=True)

        # --- LOGIKA NOTIFIKASI PINTAR ---
        # Hanya kirim pesan jika status BERUBAH (Aman -> Bahaya)
        
        if label != status_terakhir:
            if label == "Bahaya":
                pesan = f"🚨 PERINGATAN KEBAKARAN! 🚨\n\nLokasi: Rumah\nSuhu: {data['suhu']}°C\nAsap: {data['mq2_asap']}\n🔥 API TERDETEKSI!"
                kirim_notifikasi(pesan)
            
            elif label == "Siaga":
                pesan = f"⚠️ PERINGATAN SIAGA\n\nAda indikasi asap.\nLevel Asap: {data['mq2_asap']}"
                kirim_notifikasi(pesan)
                
            elif label == "Aman" and (status_terakhir == "Bahaya" or status_terakhir == "Siaga"):
                kirim_notifikasi("✅ Kondisi kembali AMAN.")

            # Update status terakhir
            status_terakhir = label

        return jsonify({'status': 'sukses', 'label': label})

    except Exception as e:
        print(f"[ERROR] {e}", flush=True)
        return jsonify({'status': 'error'})

if __name__ == '__main__':
    app.run(host='0.0.0.0', port=5000, debug=False)