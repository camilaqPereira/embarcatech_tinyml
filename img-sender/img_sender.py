import serial
import numpy as np
import time


PORT = '/dev/ttyACM0'  
BAUD_RATE = 115200
SERIAL_TIMEOUT = 3  # seconds


def load_image(file_path):
    pixels = []
    label = None

    with open(file_path) as f:
        for line in f:
            if "mnist_sample_label" in line:
                label = int(line.split("=")[1].replace(";", ""))
            if "," in line:
                for p in line.replace(",", " ").split():
                    if p.isdigit():
                        pixels.append(int(p))
    #print(np.array(pixels[:14*14], dtype=np.uint8).reshape(14,14))
    return pixels, label

    
def main():
    try:
        while True:
            print("\n=== MENU DE ENVIO ===")
            print("Digite o número da imagem (0-9) para enviar.")
            print("Digite 'q' para sair.")
            
            option = input("Sua escolha: ").strip().lower()

            if option == 'q':
                print("Saindo...")
                break

            if option.isdigit() and 0 <= int(option) <= 9:
                filename = f"mnist_sample{option}.h"
                
                # 1. Carrega Imagem
                image, label = load_image(filename)
                if image is None: continue
                
                print(f"\n\n>> Imagem {option} carregada com label {label}.")

                # 3. Envia Dados
                #print(image)
                print("\n>> Enviando dados...")

                with serial.Serial(PORT, BAUD_RATE, timeout=SERIAL_TIMEOUT) as ser:
                    time.sleep(2) # Aguarda o reset da placa
                    
                    for pixel in image:
                        ser.write(bytes([pixel]))
                        time.sleep(0.01)  # Pequena pausa para evitar sobrecarga do buffer serial

                    print("\n>> Dados enviados. Verifique a resposta na Pico...\n\n")
            
            else:
                print("\nOpção inválida.")
                    

    except serial.SerialException as e:
        print(f"\nERRO CRÍTICO NA SERIAL: {e}")
        print("Verifique se a porta está correta e se nenhum outro programa está usando ela.")
        return
    except Exception as e:
        print(f"\nERRO INESPERADO: {e}")    
        return
                
                
            
        
   
    
if __name__ == "__main__":
    main()