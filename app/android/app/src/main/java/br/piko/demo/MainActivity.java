package br.piko.demo;

import android.app.Activity;
import android.bluetooth.*;
import android.bluetooth.le.*;
import android.content.pm.PackageManager;
import android.os.*;
import android.widget.*;
import android.view.Gravity;
import java.util.UUID;
import java.nio.charset.StandardCharsets;

public class MainActivity extends Activity {
    private static final UUID SERVICE = UUID.fromString("fabe0001-8432-4210-9100-abcdef012345");
    private static final UUID AGENDA = UUID.fromString("fabe0002-8432-4210-9100-abcdef012345");
    private static final UUID CCC = UUID.fromString("00002902-0000-1000-8000-00805f9b34fb");
    private static final String EVENT = "14:30 Reuniao equipe";
    private final Handler handler = new Handler(Looper.getMainLooper());
    private BluetoothLeScanner scanner;
    private BluetoothGatt connection;
    private TextView status;
    private int anuncios;

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        LinearLayout layout = new LinearLayout(this);
        layout.setOrientation(LinearLayout.VERTICAL);
        layout.setGravity(Gravity.CENTER);
        int margem = Math.round(24 * getResources().getDisplayMetrics().density);
        layout.setPadding(margem, margem, margem, margem);
        layout.setOnApplyWindowInsetsListener((view, insets) -> {
            view.setPadding(margem + insets.getSystemWindowInsetLeft(),
                margem + insets.getSystemWindowInsetTop(),
                margem + insets.getSystemWindowInsetRight(),
                margem + insets.getSystemWindowInsetBottom());
            return insets;
        });
        status = new TextView(this);
        status.setTextSize(20);
        status.setGravity(Gravity.CENTER);
        status.setPadding(0, 0, 0, margem);
        status.setText("Piko BLE — " + EVENT);
        Button connect = new Button(this);
        connect.setText("Conectar ao Piko");
        connect.setOnClickListener(v -> start());
        layout.addView(status);
        layout.addView(connect);
        setContentView(layout);
    }

    private void start() {
        String[] permissions = Build.VERSION.SDK_INT >= 31
            ? new String[]{"android.permission.BLUETOOTH_SCAN", "android.permission.BLUETOOTH_CONNECT"}
            : new String[]{"android.permission.ACCESS_FINE_LOCATION"};
        for (String permission : permissions) {
            if (checkSelfPermission(permission) != PackageManager.PERMISSION_GRANTED) {
                requestPermissions(permissions, 1);
                return;
            }
        }
        close();
        BluetoothAdapter adapter = getSystemService(BluetoothManager.class).getAdapter();
        if (adapter == null || !adapter.isEnabled()) {
            status.setText("Ative o Bluetooth e tente novamente.");
            return;
        }
        scanner = adapter.getBluetoothLeScanner();
        status.setText("Procurando Piko…");
        if (scanner == null) {
            fail("Busca BLE indisponível. Reinicie o Bluetooth.");
            return;
        }
        anuncios = 0;
        scanner.startScan(null, new ScanSettings.Builder()
            .setScanMode(ScanSettings.SCAN_MODE_LOW_LATENCY).build(), scan);
        handler.postDelayed(timeout, 15000);
    }

    @Override public void onRequestPermissionsResult(int code, String[] names, int[] results) {
        super.onRequestPermissionsResult(code, names, results);
        if (results.length == 0) return;
        for (int result : results) {
            if (result != PackageManager.PERMISSION_GRANTED) {
                status.setText("Acesso negado. Confira as permissões do Piko BLE nas configurações.");
                return;
            }
        }
        start();
    }

    private final Runnable timeout = () -> fail(scanner != null
        ? "Piko não encontrado. Anúncios BLE recebidos: " + anuncios + "."
        : "Piko encontrado, mas a conexão não terminou.");

    private void close() {
        handler.removeCallbacks(timeout);
        if (scanner != null) scanner.stopScan(scan);
        scanner = null;
        if (connection != null) connection.close();
        connection = null;
    }

    private void fail(String message) {
        close();
        status.setText(message);
    }

    private final ScanCallback scan = new ScanCallback() {
        @Override public void onScanResult(int type, ScanResult result) {
            if (scanner == null) return;
            ScanRecord record = result.getScanRecord();
            anuncios++;
            boolean nome = "Piko".equals(result.getDevice().getName()) ||
                (record != null && "Piko".equals(record.getDeviceName()));
            boolean servico = record != null && record.getServiceUuids() != null &&
                record.getServiceUuids().contains(new ParcelUuid(SERVICE));
            if (!servico && !nome) return;
            scanner.stopScan(this);
            scanner = null;
            status.setText("Conectando…");
            connection = result.getDevice().connectGatt(MainActivity.this, false, callback,
                BluetoothDevice.TRANSPORT_LE);
        }

        @Override public void onScanFailed(int error) {
            if (scanner != null) fail("Erro na busca: " + error);
        }
    };

    private final BluetoothGattCallback callback = new BluetoothGattCallback() {
        @Override public void onConnectionStateChange(BluetoothGatt g, int result, int state) {
            handler.post(() -> {
                if (g != connection) return;
                if (result != 0 || state == BluetoothProfile.STATE_DISCONNECTED) {
                    fail("Desconectado. Toque em Conectar ao Piko.");
                } else if (state == BluetoothProfile.STATE_CONNECTED && !g.discoverServices()) {
                    fail("Falha ao buscar serviços.");
                }
            });
        }

        @Override public void onServicesDiscovered(BluetoothGatt g, int result) {
            handler.post(() -> {
                if (g != connection) return;
                BluetoothGattService service = g.getService(SERVICE);
                BluetoothGattCharacteristic c = service == null ? null : service.getCharacteristic(AGENDA);
                BluetoothGattDescriptor d = c == null ? null : c.getDescriptor(CCC);
                if (result != 0 || d == null || !g.setCharacteristicNotification(c, true)) {
                    fail("Serviço do Piko indisponível.");
                    return;
                }
                d.setValue(BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE);
                if (!g.writeDescriptor(d)) fail("Falha ao ativar notificações.");
            });
        }

        @Override public void onDescriptorWrite(BluetoothGatt g, BluetoothGattDescriptor d, int result) {
            handler.post(() -> {
                if (g != connection) return;
                handler.removeCallbacks(timeout);
                if (result != 0) fail("Falha na assinatura BLE.");
                else status.setText("Pronto. Segure o botão do Piko por 1 segundo.");
            });
        }

        @Override public void onCharacteristicChanged(BluetoothGatt g, BluetoothGattCharacteristic c) {
            if (!AGENDA.equals(c.getUuid()) || !"NEXT".equals(c.getStringValue(0))) return;
            handler.post(() -> {
                if (g != connection) return;
                c.setValue(EVENT.getBytes(StandardCharsets.US_ASCII));
                if (!g.writeCharacteristic(c)) status.setText("Falha ao enviar o evento.");
            });
        }

        @Override public void onCharacteristicWrite(BluetoothGatt g, BluetoothGattCharacteristic c, int result) {
            handler.post(() -> {
                if (g == connection) status.setText(result == 0 ? "Enviado: " + EVENT : "Erro BLE: " + result);
            });
        }
    };

    @Override protected void onDestroy() {
        close();
        super.onDestroy();
    }
}
