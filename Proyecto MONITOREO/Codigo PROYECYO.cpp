//Programado por: Anyer Galindez y Fredery Freitez.
#include <iostream>
#include <fstream>
#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <string>
#include <sstream>   //libreria para las salidas
#include <windows.h> //libreria para usar sleep
using namespace std;
//declaramos la clase absatracta que nos servira mas adelante, aqui declararemos metodos puros que usaran las clases derivadad
class DispositivoControl {
	public:
	virtual void  configurar( double valor, const string& Nombre)=0;
	virtual void procesar (double dato, time_t tiempo) =0;
	virtual void guardar() =0;
	virtual void borrarF() =0;
	virtual ~DispositivoControl() {}
};
//primera clase que usaremos con sus metodos:
class SensorTemperatura : public DispositivoControl {
	private :
	double temperatura;
	double min,max;
	time_t tiempo;
	string nombre;
	double umbral;
	const char* archivo="lecturas.txt";
	public:
		SensorTemperatura() : temperatura(0),min(0),max(0),tiempo(0), umbral(0) {} //constructor
		void configurar(double Umbral, const string& Nombre) override {
			//aqui usaremos el buffer para y demas para pedir el entorno y todo
			nombre=Nombre;
			umbral=Umbral;
			srand(static_cast<unsigned>(time(NULL)));
			time_t now= time(NULL);
			struct tm* t = localtime(&now);
			char buffer [25];
			strftime(buffer, sizeof(buffer),"[%d/%m/%Y %H:%M:%S]",t);
			ofstream fout(archivo,ios::app);
		fout << "\nEntorno " << Nombre << ": " << buffer
             << " | Umbral del LED: " << fixed << setprecision(2) << Umbral << "\n";
        fout.close();
    }
    //un metodo que nos servira mas adelante para organizar
    
     void procesar(double temperatura, time_t tiempo) override {
	    this -> tiempo = time(NULL);
        double rango = max - min;
        this -> temperatura= min + (rand() / (double)RAND_MAX) * rango;
    }
    // estos metodoas para guardar, definidos en la clase abstarcta 
       void guardar() override {
        ofstream fout(archivo, ios::app);
        fout << tiempo << " " << fixed << setprecision(2) << temperatura << "\n";
        fout.close();
    }
    //otro metodo mas que seria para organizar
    void definirRango(double Min, double Max)  {
        min= Min;
        max= Max;
}
//un metodo para sacar la temperatura y tiempo en el momento
    double getTemperatura()   { return temperatura; }
    time_t getTiempo()   { return tiempo; }
   //esto nos servira para sobrescribir el archivo o borrar todo su contenido, para Borrar historial etc.
void borrarF() override {
    ofstream fout(archivo, ios::trunc); // Sobrescribe el archivo, borrando su contenido
    fout.close();
}

};
//segunda clase derivada que usaremos
class ActuadorLED : public DispositivoControl {
	private:
    bool encendido;
    double umbral;
    time_t tiempo;
    string nombre;
    const char* archivo = "historial.dat";
public:
    ActuadorLED() : encendido(false), umbral(0), tiempo(0) {} //constructor
//metodo heredado, sobrescribiendolo
    void configurar(double Umbral, const string& Nombre) override {
        umbral = Umbral;
        nombre = Nombre;

        time_t now = time(NULL);
        struct tm* t = localtime(&now);
        char buffer[25];
        strftime(buffer, sizeof(buffer), "%d/%m/%Y %H:%M:%S", t);

        ofstream fout(archivo, ios::app);
        fout << "\nEntorno " << nombre << ": " << buffer
             << " | Umbral del LED: " << fixed << setprecision(2) << umbral << "\n";
        fout.close();
    }
// otro metodo para organizsar
    void procesar(double Temperatura, time_t Tiempo) override {
        tiempo = Tiempo;
        encendido = Temperatura >= umbral;
    }
// mas metodos para guardar archivos
    void guardar() override {
        ofstream fout(archivo, ios::app);
        fout << tiempo << " " << (encendido? "ON" : "OFF") << "\n";
        fout.close();
    }
    // un metodo para borrar el historial de los leds.
    void borrarF() override {
    ofstream fout(archivo, ios::trunc);
    fout.close();
}
    
};
//esta clase nosa ayudara a organizar todo, y hara la mayoria del trabajo para randomizar, detectar...
class Controlador {
private:
	//llamamos a las anteriores clases comp punteros:
    SensorTemperatura* sensor;
    ActuadorLED* actuador;

public:
    void setSensor(SensorTemperatura* s) { sensor = s; }
    void setActuador(ActuadorLED* a) { actuador = a; }

public:
    void configurarEntorno(double minT, double maxT, double umbral, const string& nombre) {
        sensor->definirRango(minT, maxT);
        sensor->configurar(umbral, nombre);
        actuador->configurar(umbral, nombre);
    }
    //aqui entramos en uso de larandomizacion anterior hechas en los metodos procesar, asi mismo, podiendo refistrar todo

    void monitorear(int repeticiones, int intervalo) {
        for (int i = 0; i < repeticiones; ++i) {
            sensor->procesar(0, 0);
            sensor->guardar();
            actuador->procesar(sensor->getTemperatura(), sensor->getTiempo());
            actuador->guardar();
            Sleep(intervalo * 1000);

        }
    }
//de aqui sacamos todo el infome del sensor
    void informeSensor(time_t desde, time_t hasta) {
        ifstream fin("lecturas.txt");
        string linea;
        cout << "\n--- Lecturas del sensor ---\n";
        while (getline(fin, linea)) {
            if (linea.rfind("Entorno", 0) == 0) {
                cout << "\n" << linea << "\n";
                continue;
            }
            time_t t;
            double temp;
            istringstream iss(linea);
            if (iss >> t >> temp && t >= desde && t <= hasta) {
                struct tm* tiempo = localtime(&t);
                char buffer[25];
                strftime(buffer, sizeof(buffer), "[%d/%m/%Y %H:%M:%S]", tiempo);
                cout << buffer << "  " << fixed << setprecision(2) << temp << " Grados Celsius\n";
            }
        }
        fin.close();
    }
// de aqui sacamos todo el infome del led:
    void informeLED() {
        ifstream fin("historial.dat");
        string linea;
        cout << "\n--- Historial del LED ---\n";
        while (getline(fin, linea)) {
            if (linea.rfind("Entorno", 0) == 0) {
                cout << "\n" << linea << "\n";
                continue;
            }
            time_t t;
            string estado;
            istringstream iss(linea);
            if (iss >> t >> estado) {
                struct tm* tiempo = localtime(&t);
                char buffer[25];
                strftime(buffer, sizeof(buffer), "[%d/%m/%Y %H:%M:%S]", tiempo);
                cout << buffer << "  " << estado << "\n";
            }
        }
        fin.close();
    }
    
};
//aqui empieza la clase de los validadores, esto para poder tener entradas limpias sin errores
class validadores{
	public:
	int leerEntero(const char* msg) {
    int x;
    while (true) {
        cout << msg;
        cin >> x;
        if (!cin.fail()) break;
        cin.clear(); cin.ignore(1000, '\n');
        cout << "Entrada invalida.\n";
    }
    cin.ignore(1000, '\n');
    return x;
}

double leerReal(const char* msg) {
    double x;
    while (true) {
        cout << msg;
        cin >> x;
        if (!cin.fail()) break;
        cin.clear(); cin.ignore(1000, '\n');
        cout << "Entrada invalida.\n";
    }
    cin.ignore(1000, '\n');
    return x;
}

string leerCadena(const char* msg) {
    cout << msg;
    string entrada;
    getline(cin, entrada);
    return entrada;
}
	
};
// esta la hicimos mas que todo para usar las fechas y demas, solo tiene un solo metodo, esto para mejor uso
class utilidades : public validadores{
	public:
	time_t convertirFechaManual() {
    int dd = leerEntero("  Dia (DD): ");
    int mm = leerEntero("  Mes (MM): ");
    int yyyy = leerEntero("  Año (AAAA): ");
    int hh = leerEntero("  Hora (HH): ");
    int min = leerEntero("  Minuto (MM): ");
    int ss = leerEntero("  Segundo (SS): ");

    struct tm fecha{};
    fecha.tm_mday = dd;
    fecha.tm_mon  = mm - 1;
    fecha.tm_year = yyyy - 1900;
    fecha.tm_hour = hh;
    fecha.tm_min  = min;
    fecha.tm_sec  = ss;
    fecha.tm_isdst = -1;

    return mktime(&fecha);
}
	//finalmente, el menu, donde se les da las opciones al usuario y demas.
};
int main(){
	SensorTemperatura sensor;
ActuadorLED* actuador = new ActuadorLED;
	Controlador entorno;
entorno.setSensor(&sensor);
entorno.setActuador(actuador);
	utilidades usar;
	 bool entornoListo = false;
    string nombreActual = "";
    time_t inicio;
    time_t fin;
    cout<<"Programa hecho por: \n Anyer Galindez \n Fredery Freitez\n";

    int opcion;
    do {
        cout << "\n--- Estado del entorno ---\n";
        if (!entornoListo)
            cout << "No hay entorno simulado aun.\n";
        else
            cout << " Entorno actual: " << nombreActual << "\n";

        cout << "\nMenu:\n"
             << "0. Configurar entorno de simulacion\n"
             << "1. Iniciar monitoreo\n"
             << "2. Ver lecturas del sensor completas\n"
             << "3. Ver lecturas del sensor por fecha\n"
             << "4. Ver historial del LED\n"
             << "5. Borrar historial o lecturas\n"
             << "6. Salir\n";
        opcion = usar.leerEntero("Opcion: ");

        switch (opcion) {
        case 0: {
            string nombre = usar.leerCadena("Nombre del entorno: ");
            double minT = usar.leerReal("Temperatura minima: ");
            double maxT;
            do {
                maxT = usar.leerReal("Temperatura maxima: ");
                if (maxT <= minT)
                    cout << "\nDebe ser mayor que el minimo.\n";
            } while (maxT <= minT);

            double umbral;
            do {
                umbral = usar.leerReal("Umbral del LED: ");
                if (umbral < minT || umbral > maxT)
                    cout << "Debe estar entre " << minT << " y " << maxT << ".\n";
            } while (umbral < minT || umbral > maxT);
            entorno.configurarEntorno(minT, maxT, umbral, nombre);
            actuador->configurar(umbral, nombre);
            entornoListo = true;
            nombreActual = nombre;
            cout << "\nEntorno configurado correctamente.\n";
            break;
        }
        case 1: {
            if (!entornoListo) {
                cout << "\nPrimero debes configurar un entorno de simulacion.\n";
                break;
            }
            int intervalo = usar.leerEntero("Intervalo en segundos: ");
            int repeticiones = usar.leerEntero("Numero de lecturas: ");
            cout << "\nIniciando monitoreo...\n";
            for (int i = 0; i < repeticiones; ++i) {
                sensor.procesar(0,0);
                sensor.guardar();
                actuador->procesar(sensor.getTemperatura(), sensor.getTiempo());
                actuador->guardar();
                Sleep(intervalo * 1000);

            }
            cout << "\nMonitoreo finalizado.\n";
            break;
        }
            case 2:
            	inicio=1735689600;
            	fin=1830288000;
            	entorno.informeSensor(inicio,fin);
            	
            	
            	break;
        case 3: {
             inicio= usar.convertirFechaManual();
             fin= usar.convertirFechaManual();
            if (inicio != -1 && fin != -1)
                entorno.informeSensor( inicio, fin);
            break;
        }
        case 4:
            entorno.informeLED();
            break;
        case 5:
        	do{
            cout << "\nElija que archivo borrar:\n";
            cout<< " 1.Borrar Historial de temperatura\n";
            cout<< " 2.Borrar Historial del estado del LED\n";
            cout<< " 3.Borrar ambos\n";
            opcion=usar.leerEntero("Opcion: ");
            if(opcion==1){
            	cout<<"\nBorrando...\n";
            	sensor.borrarF();
            	cout<<"\nBorrado exitoso.\n";
			}
			else if(opcion==2){
				cout<<"\nBorrando...\n";
            	actuador->borrarF();
            	cout<<"\nBorrado exitoso.\n";
			}
			else if(opcion==3){
				cout<<"\nBorrando...\n";
            	sensor.borrarF();
            	actuador->borrarF();
            	cout<<"\nBorrado exitoso.\n";
			}
			else{
				cout<<"\nElija una opcion correcta\n";
			}
		}while (opcion != 1 && opcion != 2 && opcion != 3);
			
            break;
            case 6:
            cout<<"\nSaliendo...\n";
            break;
        default:
            cout << "\nOpcion invalida.\n";
        }
    } while (opcion != 6);
	
	
	return 0;
}
