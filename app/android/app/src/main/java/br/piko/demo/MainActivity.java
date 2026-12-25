package br.piko.demo;

import android.app.Activity;
import android.content.ContentUris;
import android.database.Cursor;
import android.net.Uri;
import android.provider.CalendarContract.Instances;
import java.text.Normalizer;
import java.util.Calendar;

import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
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
    private final ExecutorService consultas = Executors.newSingleThreadExecutor();
    private final Handler handler = new Handler(Looper.getMainLooper());
    private BluetoothLeScanner scanner;
    private volatile BluetoothGatt connection;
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
        status.setText("Piko BLE — Próximo compromisso da agenda");
        Button connect = new Button(this);
        connect.setText("Conectar ao Piko");
        connect.setOnClickListener(v -> start());
        layout.addView(status);
        layout.addView(connect);
        setContentView(layout);
    }

    private void start() {
        String[] permissions = Build.VERSION.SDK_INT >= 31
            ? new String[]{"android.permission.READ_CALENDAR", "android.permission.BLUETOOTH_SCAN", "android.permission.BLUETOOTH_CONNECT"}
            : new String[]{"android.permission.READ_CALENDAR", "android.permission.ACCESS_FINE_LOCATION"};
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

    private byte[] mensagem(String aviso) {
        return ("--:-- " + aviso).getBytes(StandardCharsets.US_ASCII);
    }

    private byte[] proximoEvento(boolean incluirData) {
        long agora = System.currentTimeMillis();
        Uri.Builder uri = Instances.CONTENT_URI.buildUpon();
        ContentUris.appendId(uri, agora);
        ContentUris.appendId(uri, agora + 365L * 86400000L);
        String filtro = Instances.VISIBLE + "=1 AND " + Instances.ALL_DAY + "=0 AND "
            + Instances.BEGIN + ">? AND " + Instances.STATUS + " IS NOT " + Instances.STATUS_CANCELED + " AND "
            + Instances.SELF_ATTENDEE_STATUS + " IS NOT " + android.provider.CalendarContract.Attendees.ATTENDEE_STATUS_DECLINED;
        try (Cursor eventos = getContentResolver().query(uri.build(),
                new String[]{Instances.BEGIN, Instances.TITLE}, filtro,
                new String[]{Long.toString(agora)}, Instances.BEGIN + " ASC")) {
            if (eventos == null) return mensagem("Erro na agenda");
            if (!eventos.moveToFirst()) return mensagem("Sem eventos");
            Calendar data = Calendar.getInstance();
            data.setTimeInMillis(eventos.getLong(0));
            Calendar dia = Calendar.getInstance(data.getTimeZone());
            dia.setTimeInMillis(agora);
            int distancia = 0;
            while (distancia < 2 && (dia.get(Calendar.YEAR) != data.get(Calendar.YEAR)
                    || dia.get(Calendar.DAY_OF_YEAR) != data.get(Calendar.DAY_OF_YEAR))) {
                dia.add(Calendar.DATE, 1);
                distancia++;
            }
            String titulo = eventos.isNull(1) ? "" : eventos.getString(1);
            // O OLED usa uma fonte ASCII e o pacote BLE tem 20 bytes.
            titulo = Normalizer.normalize(titulo, Normalizer.Form.NFD)
                .replaceAll("\\p{M}+", "").replaceAll("[^ -~]+", " ")
                .replaceAll(" +", " ").trim();
            if (titulo.isEmpty()) titulo = "Sem titulo";
            if (!incluirData) {
                String hora = new java.text.SimpleDateFormat("HH:mm", java.util.Locale.ROOT).format(data.getTime());
                return (hora + " " + titulo.substring(0, Math.min(14, titulo.length()))).getBytes(StandardCharsets.US_ASCII);
            }
            // Marcador, distância (0 hoje, 1 amanhã, 2 demais), dia, mês, hora, minuto.
            byte[] pacote = new byte[6 + Math.min(14, titulo.length())];
            pacote[0] = 1;
            pacote[1] = (byte) distancia;
            pacote[2] = (byte) data.get(Calendar.DAY_OF_MONTH);
            pacote[3] = (byte) (data.get(Calendar.MONTH) + 1);
            pacote[4] = (byte) data.get(Calendar.HOUR_OF_DAY);
            pacote[5] = (byte) data.get(Calendar.MINUTE);
            System.arraycopy(titulo.getBytes(StandardCharsets.US_ASCII), 0, pacote, 6, pacote.length - 6);
            return pacote;
        } catch (SecurityException e) {
            return mensagem("Sem permissao");
        } catch (RuntimeException e) {
            return mensagem("Erro na agenda");
        }
    }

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
            String pedidoAgenda = c.getStringValue(0);
            boolean incluirData = "NEXT2".equals(pedidoAgenda);
            if (!AGENDA.equals(c.getUuid()) || (!incluirData && !"NEXT".equals(pedidoAgenda))) return;
            if (g != connection) return;
            long pedido = SystemClock.elapsedRealtime();
            consultas.execute(() -> {
                byte[] evento = proximoEvento(incluirData);
                handler.post(() -> {
                    if (g != connection) return;
                    if (SystemClock.elapsedRealtime() - pedido >= 5000) {
                        status.setText("Consulta demorada. Tente novamente.");
                        return;
                    }
                    c.setValue(evento);
                    if (!g.writeCharacteristic(c)) status.setText("Falha ao enviar o evento.");
                });
            });
        }

        @Override public void onCharacteristicWrite(BluetoothGatt g, BluetoothGattCharacteristic c, int result) {
            handler.post(() -> {
                if (g == connection) status.setText(result == 0 ? "Resposta enviada ao Piko." : "Erro BLE: " + result);
            });
        }
    };

    @Override protected void onDestroy() {
        close();
        consultas.shutdownNow();
        super.onDestroy();
    }
}
