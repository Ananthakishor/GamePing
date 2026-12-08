#include <stdio.h>
#include <string.h>
#include <math.h>
#include <unistd.h>
#include <time.h>
#include <sys/socket.h>
#include <netinet/ip_icmp.h>
#include <arpa/inet.h>
#include <sys/time.h>


float getPing()
{
    // Create socket
    int sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_ICMP);

    if (sock < 0)
    {
        perror("Socket error");
        return -1;
    }

    // Set timeout
    struct timeval timeout = {2, 0};

    if (setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO,
                   &timeout, sizeof(timeout)) < 0)
    {
        close(sock);
        return -1;
    }

    // Set destination address
    struct sockaddr_in dest = {0};

    dest.sin_family = AF_INET;
    inet_pton(AF_INET, "8.8.8.8", &dest.sin_addr);

    // Create ICMP request
    struct icmphdr request = {0};
    static unsigned short sequence = 0;

    request.type = ICMP_ECHO;
    request.un.echo.sequence = htons(++sequence);

    // Record starting time
    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    // Send packet
    if (sendto(sock, &request, sizeof(request), 0,
               (struct sockaddr *)&dest,
               sizeof(dest)) < 0)
    {
        close(sock);
        return -1;
    }

    // Receive reply
    struct icmphdr reply;
    struct sockaddr_in source = {0};
    socklen_t len = sizeof(source);

    int bytes = recvfrom(sock, &reply, sizeof(reply), 0,
                         (struct sockaddr *)&source, &len);

    clock_gettime(CLOCK_MONOTONIC, &end);
    close(sock);

    if (bytes < (int)sizeof(reply) ||
        reply.type != ICMP_ECHOREPLY ||
        reply.un.echo.sequence != request.un.echo.sequence ||
        source.sin_addr.s_addr != dest.sin_addr.s_addr)
    {
        return -1;
    }

    // Calculate round-trip time
    float latency =
        (end.tv_sec - start.tv_sec) * 1000.0 +
        (end.tv_nsec - start.tv_nsec) / 1000000.0;

    return latency;
}

void saveLog(float ping, float loss, float jitter, int lagSpikes)
{
    FILE *file = fopen("network_log.csv", "a");

    if (file == NULL)
    {
        printf("Error opening log file\n");
        return;
    }

    time_t now = time(NULL);
    char timestamp[32];

    strftime(timestamp, sizeof(timestamp),
             "%Y-%m-%d %H:%M:%S", localtime(&now));

    fprintf(file, "%s,%.2f,%.2f,%.2f,%d\n",
            timestamp, ping, loss, jitter, lagSpikes);

    fclose(file);
}

void displayDashboard(float ping, int sent, int received,
                      float loss, float jitter,
                      int lagSpikes, float threshold)
{
    printf("\033[2J\033[H");

    printf("================================\n");
    printf("        GAMEPING v1.0\n");
    printf("================================\n");

    printf("Target: 8.8.8.8\n");

    if (ping == -1)
        printf("\033[31mStatus: CONNECTION CHECK FAILED\033[0m\n");
    else
        printf("\033[32mStatus: CONNECTED\033[0m\n");

    printf("--------------------------------\n");

    if (ping == -1)
        printf("Ping: Unavailable\n");
    else
        printf("Ping: %.2f ms\n", ping);

    printf("Packets sent: %d\n", sent);
    printf("Packets received: %d\n", received);
    printf("Packet loss: %.2f%%\n", loss);

    if (jitter == -1)
        printf("Jitter: Unavailable\n");
    else
        printf("Jitter: %.2f ms\n", jitter);

    printf("Lag spikes: %d\n", lagSpikes);

    if (ping > threshold)
        printf("\033[33mWARNING: HIGH LATENCY!\033[0m\n");

    printf("================================\n");
    printf("Log: network_log.csv\n");
    printf("Press Ctrl+C to exit\n");

    fflush(stdout);
}


int main()
{
    int sent = 0;
    int received = 0;
    float previousPing = -1;
    float totalDiff = 0;
    int diffCount = 0;
    float threshold = 100.0;
    int lagSpikes = 0;

    while (1)
    {
        sent++;
        float ping = getPing();

        if (ping != -1)
        {
            received++;

            if (previousPing != -1)
            {
                totalDiff += fabsf(ping - previousPing);
                diffCount++;
            }

            previousPing = ping;

            if (ping > threshold)
                lagSpikes++;
        }

        float loss = ((float)(sent - received) / sent) * 100;

        float jitter = -1;

        if (diffCount > 0)
            jitter = totalDiff / diffCount;

        saveLog(ping, loss, jitter, lagSpikes);

        displayDashboard(ping, sent, received,
                         loss, jitter, lagSpikes, threshold);

        sleep(1);
    }

    return 0;
}