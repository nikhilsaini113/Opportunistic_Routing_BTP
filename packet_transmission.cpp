#include <iostream>
#include <string>
#include <fstream>
#include <stdio.h>
#include <conio.h>
#include <math.h>
#include <stdlib.h>
#include <time.h>
using namespace std;
#define IM1 2147483563
#define IM2 2147483399
#define AM (1.0/IM1)
#define IMM1 (IM1-1)
#define IA1 40014
#define IA2 40692
#define IQ1 53668
#define IQ2 52774
#define IR1 12211
#define IR2 3791
#define NTAB 32
#define NDIV (1+IMM1/NTAB)
#define EPS 1.2e-7
#define RNMX (1.0-EPS)
int N;//Total number of destinations
int NN;//Total number of nodes in the network
int SS;//Source node
int PP;
int pnum;//it holds the number of packets per batch, used for checking whether all the destinations have received 'N' Innovative packets or not (inside Txfunction)
int Sign;//it is used to return count back to the main program (when Sign ==N, count will be returned back to the main program)
int BB;//Number of batchs to transmit to the destination set DS
int DSpacket[5][1000];//Maximum number of packets in each destination can be 3000(maximum batch size), and maximum number of destinations can be 5(we have used 4 by the way)
int packet[35][1000];//initial packets at each node would be zero, 35 says maximum number of nodes in network with maximum batch size can be 3000
#define c 0
time_t RandGlob=time(NULL);//used to generate random number
int destpkts[10];//used to check whether all the destination has received 'N' Innovative packets or not (inside Txfunction)
int Destlistno[9];//used to store destinations
int NPac[35];
float eTx[30][30];//stores etx of every nodes in the network
int Fsetno[30][512][20];//stores forwarder set of every node, size 30 is for particular node, size 512 is for destination set and size 20 is used for the nodes acting as forwarders
float Routdis[512][30];//size 512 is for destination set, size 30 is for particular node of the network
float coRR[30][300];//size 30 is for particular node of the network, size 300 is for correlation between different combinations of forwarding nodes
int FSD[5][6];// Says that maximum forwarders can be six and maximum number of destinations can be 5, FSD[a][b] keeps the forwarding nodes which covers a^th destination
int sourcRxarray[30];//each node of the network is acting as a source is stored in this
int Rewcopy[35];//this holds the number of actual forwarders (RnodeHavecopy) which are used to cover the destination subset
int RnodeHavecopy[40][9];//this holds the actual forwarders from nodeHavecopy(neighbors of source s) which are used to cover the destination subset
int Txfunction(int,int,int,int[5][1000],float[30][512],int [],int [],int[30][9],int[]);//used to decide number of transmissions
float randomgeneration(long);//used to generate random numbers (program is obtained from book numerical recipes )
int Fselection(int,int,int,int[5][1000],float[30][512],int [],int [],int[30][9],int[]);//used to decide the actual forwarding nodes and dpackets (dpackets explained below)
int main()
{
    int count=0,xx,DD,BB,Sign=0;//initialize count=0; DD is destns (whole number form),PP is number of packets,BB is number of batchs, initialize Sign=0
    int mlink,maxlink;//used to store correlations between nodes of the network
    int vt,m,i1,j1,n1,ew[30],ew1[300]; //variables used to store correlation between nodes of the network
    int myvalue[9];
    float x[30][512];
    int seedlist[9];
    float value,value11,probproduct;
    int nodeHave[30][9];
    int nodet[9],nodent[9],myvaluet[9],myvaluent[9];
    int packrqd[5];
    FILE *fp,*rp;
    char name[30],name1[30],ch;
    printf("Enter total number of nodes present in network: ");
    cin >> NN;//Total number of nodes of the network is stored in NN
    printf("Enter Number of Destinations: ");
    cin >> N;//Total number of Destinations are stored in N
    DD=pow(2,N)-1;//Destination Set in whole number form is stored in DD
    printf("Enter the name of file from which we input the ETX values of network\n(format:filename.txt): ");
    cin >> name;//etx file name is stored in name
    fp=fopen(name,"r");//open the file, start reading the values
    for(int i=0; i<NN; i++) //this loop will store the etx values from the file into the two dimensional array eTx[][]
        for(int j=0; j<NN; j++)
        {
            fscanf(fp,"%f",&eTx[i][j]);
        }
    fclose(fp);
    fp=fopen("dest.txt","r");
    for(int i=0; i<N; i++) //this loop is used to store the destination in an array named Destlistno from the file dest.txt
        fscanf(fp,"%d",&Destlistno[i]);
    fclose(fp);
    printf("Enter maximum number of links a node can have: ");
    cin >> mlink;//maximum number of links is stored in mlink
    maxlink=pow(2,mlink);//maxlink stores 2nd power of mlink
    fp=fopen("correlation.txt","r");
    for(int i=0; i<NN; i++) //this loop is used to store the correlation values in a two dimensional array named coRR[][] from the file correlation.txt
        for(int j=0; j<maxlink; j++)
        {
            fscanf(fp,"%f",&coRR[i][j]);
        }
    fclose(fp);
    fp=fopen("forwarderset.txt","r");
    for(int i=0; i<NN; i++) //this loop is used to store the forwarding nodes of source i for destination j, k is among the nodes of the network acting as a forwarders
        for(int j=1; j<=DD; j++)
            for(int k=0; k<NN; k++)
            {
                fscanf(fp,"%d",&Fsetno[i][j][k]);
            }
    fclose(fp);
    fp=fopen("routecost.txt","r");
    for(int i=0; i<NN; i++) //this loop is used to store the routecost for destination j from the i^th node
        for(int j=1; j<=DD; j++)
        {
            fscanf(fp,"%f",&Routdis[j][i]);
        }
    fclose(fp);
    for(int s=0; s<NN; s++)
    {
        //this loop is used to determine the slot x[][] which will be used to determine where the packet falls in
        probproduct=0;//initialize it to 0
        ew[s]=0;//initialize it to 0
        //for(int k=0;k<NN;k++)
        //if(Fsetno[s][DD][k]!=99)
        //{
        //nodeHave[s][ew[s]]=Fsetno[s][DD][k];
        //ew[s]++;
        // }
        for(int i=0; i<NN; i++) //this loop is used to store the neighboring nodes of source S in a two dimensional array nodeHave[][] and ew[] stores the size of neighboring nodes
            if(eTx[s][i]<100 && eTx[s][i]!=0)
            {
                nodeHave[s][ew[s]]=i;
                ew[s]++;
            }
        for(int i=0; i<ew[s]; i++)
            myvalue[i]=i;//stores the position of ew
        for(int i=0; i<ew[s]; i++) //adds up the probability of success of the neighboring nodes at once and store it on probproduct
            probproduct=probproduct+1/eTx[s][nodeHave[s][i]];
        ew1[s]=pow(2,ew[s]);//ew1 is 2 to the power ew
        for(int p=0; p<ew1[s]; p++)
            x[s][p]=55;//initialize the slots with the value 55
        for(int a1=0; a1<ew[s]; a1++)
        {
            //this loop will give us the 1st case of x[][] i.e.x[s][0] which signifies the slot where no packet is been received
            m=1;
            value=0; //** One important point to be noted is, correlation between the neighboring nodes are stored as shown in the below example
//suppose s=0, having neighboring nodes as 1, 2 and 3. Then, 3 2 1 is in 2^2, 2^1, 2^0. That is correlation between link 0-3 and link 0-1 is seen as 1  0  1 and so on.........
            for(int b1=a1-1; b1>=0; b1--)
            {
                vt=pow(2,myvalue[a1])+pow(2,myvalue[b1]);
                value=value+(pow(-1,m))*(coRR[s][vt]);
            }
            probproduct=probproduct+value;
            m++;
            value=0;
            for(int c1=a1-1; c1>=0; c1--)
                for(int c2=c1-1; c2>=0; c2--)
                {
                    vt=pow(2,myvalue[a1])+pow(2,myvalue[c2])+pow(2,myvalue[c1]);
                    value=value+(pow(-1,m))*(coRR[s][vt]);
                }
            probproduct=probproduct+value;
            m++;
            value=0;
            for(int c1=a1-1; c1>=0; c1--)
                for(int c2=c1-1; c2>=0; c2--)
                    for(int d1=c2-1; d1>=0; d1--)
                    {
                        vt=pow(2,myvalue[a1])+pow(2,myvalue[d1])+pow(2,myvalue[c2])+pow(2,myvalue[c1]);
                        value=value+(pow(-1,m))*(coRR[s][vt]);
                    }
            probproduct=probproduct+value;
            m++;
            value=0;
            for(int c1=a1-1; c1>=0; c1--)
                for(int c2=c1-1; c2>=0; c2--)
                    for(int d1=c2-1; d1>=0; d1--)
                        for(int d2=d1-1; d2>=0; d2--)
                        {
                            vt=pow(2,myvalue[a1])+pow(2,myvalue[d1])+pow(2,myvalue[c2])+pow(2,myvalue[c1])+pow(2,myvalue[d2]);
                            value=value+(pow(-1,m))*(coRR[s][vt]);
                        }
            probproduct=probproduct+value;
            m++;
            value=0;
            for(int c1=a1-1; c1>=0; c1--)
                for(int c2=c1-1; c2>=0; c2--)
                    for(int d1=c2-1; d1>=0; d1--)
                        for(int d2=d1-1; d2>=0; d2--)
                            for(int e1=d2-1; e1>=0; e1--)
                            {
                                vt=pow(2,myvalue[a1])+pow(2,myvalue[d1])+pow(2,myvalue[c2])+pow(2,myvalue[c1])+pow(2,myvalue[d2])+pow(2,myvalue[e1]);
                                value=value+(pow(-1,m))*(coRR[s][vt]);
                            }
            probproduct=probproduct+value;
            m++;
            value=0;
            for(int c1=a1-1; c1>=0; c1--)
                for(int c2=c1-1; c2>=0; c2--)
                    for(int d1=c2-1; d1>=0; d1--)
                        for(int d2=d1-1; d2>=0; d2--)
                            for(int e1=d2-1; e1>=0; e1--)
                                for(int e2=e1-1; e2>=0; e2--)
                                {
                                    vt=pow(2,myvalue[a1])+pow(2,myvalue[d1])+pow(2,myvalue[c2])+pow(2,myvalue[c1])+pow(2,myvalue[d2])+pow(2,myvalue[e1])+pow(2,myvalue[e2]);
                                    value=value+(pow(-1,m))*(coRR[s][vt]);
                                }
            probproduct=probproduct+value;
        }
        x[s][0]=1-probproduct;//this holds the slot from 0-x[s][0], which shows the case of no packet reception
        for(int p=1; p<ew1[s]; p++) //now here in this case, continuing our previous example where source=0 with neighboring nodes 1, 2 and 3.
        {
            //in x[s][p], p=1 says when packet is received at node 3 only, p=2 when packet is received at node 2 only and so on....
            i1=0;
            j1=0;
            for(int t1=0; t1<ew[s]; t1++)
            {
                nodet[t1]=55;
                nodent[t1]=55;
                myvaluet[t1]=55;
                myvaluent[t1]=55;
            }
            n1=p;
            for(int k=0; k<ew[s]; k++)
                seedlist[k]=0;
            for(int k=ew[s]-1; k>=0; k--)
            {
                seedlist[k]=n1%2;
                n1=n1/2;
            }
            for(int r=0; r<ew[s]; r++)
            {
                if(seedlist[r]==1)
                {
                    nodet[i1]=nodeHave[s][r];
                    //printf("%d\t",nodet[i1]);
                    i1++;
                }
                else
                {
                    nodent[j1]=nodeHave[s][r];
                    //printf("%d\t",nodent[j1]);
                    j1++;
                }

            }
            int s1,s2;
            s1=0,s2=0;
            for(int t1=0; t1<ew[s]; t1++)
                for(int t2=0; t2<ew[s]; t2++)
                {
                    if(nodet[t1]==nodeHave[s][t2])
                    {
                        myvaluet[s1]=t2;
                        //printf("%d\t",myvaluet[s1]);
                        s1++;
                    }
                    if(nodent[t1]==nodeHave[s][t2])
                    {
                        myvaluent[s2]=t2;
                        //printf("%d\t",myvaluent[s2]);
                        s2++;
                    }
                }
            //printf("%d\t",myvalue[t1]);
            int ms,vt1=0,vt2=0;
            if(i1==1)
            {
                value11=1/eTx[s][nodet[0]];
                //printf("%f\t",value11);
                vt1=pow(2,myvaluet[0]);
            }
            if(i1>1)
            {
                vt1=0;
                for(int t1=0; t1<i1; t1++)
                    vt1=vt1+pow(2,myvaluet[t1]);
                value11=coRR[s][vt1];
            }
            ms=1;
            for(int t2=0; t2<j1; t2++)
            {
                vt2=vt1+pow(2,myvaluent[t2]);
                value11=value11+coRR[s][vt2]*pow(-1,ms);
            }
            ms++;
            for(int t2=0; t2<j1; t2++)
                for(int a1=t2+1; a1<j1; a1++)
                {
                    vt2=vt1+pow(2,myvaluent[t2])+pow(2,myvaluent[a1]);
                    value11=value11+coRR[s][vt2]*pow(-1,ms);
                }
            ms++;
            for(int t2=0; t2<j1; t2++)
                for(int a1=t2+1; a1<j1; a1++)
                    for(int a2=a1+1; a2<j1; a2++)
                    {
                        vt2=vt1+pow(2,myvaluent[t2])+pow(2,myvaluent[a1])+pow(2,myvaluent[a2]);
                        value11=value11+coRR[s][vt2]*pow(-1,ms);
                    }
            ms++;
            for(int t2=0; t2<j1; t2++)
                for(int a1=t2+1; a1<j1; a1++)
                    for(int a2=a1+1; a2<j1; a2++)
                        for(int a3=a2+1; a3<j1; a3++)
                        {
                            vt2=vt1+pow(2,myvaluent[t2])+pow(2,myvaluent[a1])+pow(2,myvaluent[a2])+pow(2,myvaluent[a3]);
                            value11=value11+coRR[s][vt2]*pow(-1,ms);
                        }
            ms++;
            for(int t2=0; t2<j1; t2++)
                for(int a1=t2+1; a1<j1; a1++)
                    for(int a2=a1+1; a2<j1; a2++)
                        for(int a3=a2+1; a3<j1; a3++)
                            for(int a4=a3+1; a4<j1; a4++)
                            {
                                vt2=vt1+pow(2,myvaluent[t2])+pow(2,myvaluent[a1])+pow(2,myvaluent[a2])+pow(2,myvaluent[a3])+pow(2,myvaluent[a4]);
                                value11=value11+coRR[s][vt2]*pow(-1,ms);
                            }
            ms++;
            for(int t2=0; t2<j1; t2++)
                for(int a1=t2+1; a1<j1; a1++)
                    for(int a2=a1+1; a2<j1; a2++)
                        for(int a3=a2+1; a3<j1; a3++)
                            for(int a4=a3+1; a4<j1; a4++)
                                for(int a5=a4+1; a5<j1; a5++)
                                {
                                    vt2=vt1+pow(2,myvaluent[t2])+pow(2,myvaluent[a1])+pow(2,myvaluent[a2])+pow(2,myvaluent[a3])+pow(2,myvaluent[a4])+pow(2,myvaluent[a5]);
                                    value11=value11+coRR[s][vt2]*pow(-1,ms);
                                }
            x[s][p]=x[s][p-1]+value11;
        } // till here we will get to know the slots where packets may fall in
        /*printf("\n For source = %d\n",s);
        for(int p=0;p<ew1[s];p++)
        printf("%f\t",x[s][p]);
        printf("\n");
        for(int l=0;l<ew[s];l++)
             printf("%d\t",nodeHave[s][l]);*/
    }

    /*for(int a=0;a<NN;a++)
       {printf("\nFor node is %d\n",a);
    for(int b=1;b<=DD;b++)
        printf("%f\t",Routdis[b][a]);}*/
    printf("\nEnter number of Batchs: ");
    cin>>BB;
    printf("\nEnter number of packets per batch: ");
    cin>>PP;
    printf("\nEnter Source node: ");
    cin >> SS;
    while(Routdis[DD][SS]==99)
    {
        printf("\nSource node %d cannot reach all destinations.\nEnter another node as source: ",SS);
        cin>>SS;
    }
    pnum=PP;
    float dpp=PP;
    float countnew=0;
    float xx2;
    float countnew2;
    for(int i=0; i<BB; i++) // We are doing batch by batch transmissions
    {
        for(int j=0; j<N; j++)
        {
            destpkts[j]=0;
            packrqd[j]=PP;
        }
        for(int i=0; i<35; i++) //used for checking the number of packets received at the destination nodes
            NPac[i]=0;
        if(N<4)
        {
            for(int k=N; k<4; k++)
                destpkts[k]=PP;
        }
        for(int l=0; l<N; l++) // Initialize the number of packets in the forwarders FS of S which covers destinations to be null
            for(int m=0; m<PP; m++)
                DSpacket[l][m]=0;
        xx=count;
        //printf("\npacket=%d",i+1);
        count=Txfunction(SS,PP,DD,DSpacket,x,ew,ew1,nodeHave,packrqd);
        xx2=count-xx;
        //printf("\ncountnew is %f",xx2);
        xx2=xx2/dpp;
        countnew=countnew+xx2;
    }
    countnew2=countnew/BB;
    printf("\nMean number of transmissions required to transmit message of size %d is %f ",PP,countnew2);
    printf("\nEnter the name of file to store output: ");
    cin >> name1;
    rp=fopen(name1,"w");
    //printf("\nTotal number pf transmission are %d",count);
    fprintf(rp,"Mean number of transmission is %1.4f",countnew2);
}
int Txfunction(int s,int pp,int des,int dpacket[5][1000],float xcopy[30][512], int ewcopy[], int ew1copy[], int nodeHavecopy[30][9],int ppackrqd[])
{
    static int count;//used to count total number of transmissions
    float rand,r;//used to store random number
    static long seed=time(NULL);// different seeds are used for generating random number
    int mpacket[5][1000];//stores missing packets for each destination (maximum can be 5) and maximum number of missing packets can be 2000
    int t1[10];//tells about the number of packets at each destination after first if loop where the aim was to transmit packets to at least one FSD(any node of a FSD)
    int c1[10];//is the counter used inside the second if condition of Txfunction, which should be less than the number of packets lost in the actual forwarding nodes
    int zq[10];//is the counter used inside the second if condition which is used to fill up the missing packets of the actual forwarding nodes
    int tt1[10];//total number of packets received at the destination after two if conditions
    int xf[30];
    int p[30];//xf[] stores the destination in the form of order of 2 which has to be covered by source s, p[] stores the size of forwarding nodes of s to cover a destination
    int d;
    int pstore[10];//pstore stores the number of missing packets at each destination
    int n,n1;
    int Tocoverdes[10];//Tocoverdes holds the destinations from Destlistno which is covered by the source s
    int seedlistcopy[9];//used for finding the packets in the neighboring nodes of source s
    int At[5];//used to know about the destinations (in binary form) which has to be covered by source s
    int destnunserved=0,b,h2,destnbinary[10];//destnunserved and destnbinary[] is used for checking the destinations covered by source or not
    int N2=0,za=0;//'N2' gives us the number of destinations to be covered by source s and 'za' gives us the size of actual forwarding nodes
    int DRnodeHavecopy[10];//are the nodes among Destlistno which are missing some packets which has to be covered by nodes of NoDRnodeHavecopy
    int mDRnodeHavecopy[10];
    int NoDRnodeHavecopy[10];//are among the FS which has to forward the packets to the DSS
    int mNoDRnodeHavecopy[10];
    int pacdcount[10];//used variables
    int cg[10];//used variables
    int mcg[10];
    int hd[10];//used variables
    int hhd[10];
    int aflag[10];
    int hpack[10];
    float valuemb,minmb,addmb,summb,minsummb,routecostmb;
    int nodemb,nodemb1,qtotmb,flagmb,desunservedmb,tempmb,q,nmb,countermb,hptg,Ncheck;
    int desservedmb[10],tbinarymb[10],onodemb[10],odesmb[10],dbinarymb[10],copynodemb[10],copydesmb[10],optsetmb[10],optdesmb[10],storeoptsetmb[10],storeoptdesmb[10];
    int cDestlistno[10];//used variables
    int missingpac[35][500];//stores the missing packets of nodes of DRnodeHavecopy
    int Recpacket[35][500];//used to store the packets present in NoDRnodeHavecopy whcih is to be transferred to nodes of DRnodeHavecopy
    int dpacketmb[5][1000];//is used to store the dpackes when destunserved < des
    //printf("\nSource is %d with number of packets to forward is %d to destination subset %d",s,pp,des);
    int fselectno=0;//is used to see whether source s needs forwarders or not, if not then we won't go towards NoDRnodeHavecopy and DRnodeHavecopy
    Rewcopy[s]=0;
    for(int i=0; i<ewcopy[s]; i++)
        for(int k=0; k<ewcopy[s]; k++)
            if(nodeHavecopy[s][i]==Fsetno[s][des][k])
            {
                RnodeHavecopy[s][za]=nodeHavecopy[s][i];//RnodeHavecopy holds the actual forwarders which should participate for forwarding the packets
                Rewcopy[s]++;//Rewcopy holds the size of the actual forwarders for source s
                za++;//za gives us the size of the actual forwarders for source s
            }
    Ncheck=0;
    /*printf("\n For source node %d RnodeHavecopies are........\n",s);
     for(int i=0;i<za;i++)
        printf("%d\t",RnodeHavecopy[s][i]);
     printf("\nRewcopy is %d",Rewcopy[s]);*/
    for(int sa=0; sa<N; sa++)
    {
        t1[sa]=0;    //initialize these variables, will be used after first if condition
        c1[sa]=0;
        tt1[sa]=0;
        zq[sa]=0;
        pstore[sa]=0;
        At[sa]=0;
    }
    h2=des;//h2 holds DS (in whole number form)
    for(int k=0; k<N; k++)
    {
        //At stores the destinations (in the order of 2) which has to be covered by source s
        At[k]=h2%2;//if des=5, then At[]=(101),if des=6, At[]=(110) and so on.....
        h2=h2/2;
        if(At[k]==1)
            N2++;//N2 gives us the number of destinations to be covered by source s
    }
    /*printf("\n Status of dpackets before any updation......");
    for(int i=0;i<N2;i++)
          { printf("\n");
            for(int m=0;m<pp;m++)
            printf("%d",dpacket[i][m]);
          }*/
    if(N2<4) //if the number of destinations are less than 4, then we are putting that extra dpackets out of our conditional case
    {
        for(int t=N2; t<4; t++)
        {
            tt1[t]=pp;//for extra destination case, we are nullifying its number of packets by making it equal to tt1
            for(int m=0; m<pp; m++)
                dpacket[t][m]=78;//this is done just to satisfy our if conditions used below
        }
    }
    /*printf("\n Status of dpackets are......");//used for checking purpose, status of dpackets
    for(int i=0;i<4;i++)
          {
            printf("\n");
            for(int m=0;m<pp;m++)
            printf("%d",dpacket[i][m]);
          }*/
    int tp=0; //Holding destinations individually in an array xf (in the order of 2)
    for(int j=N-1; j>=0; j--)
    {
        if(At[j]==1)
        {
            xf[tp]=pow(2,j);//**for ex if DS ={4, 5, 6} then, third destination has zeroth power of 2(i.e. 1), 2nd destination has 1st order of 2(i.e.2), 1st destination has 2nd order of 2(i.e. 4) and so on........
            //printf("\n xf for source %d is %d",s,xf[tp]);
            tp++;
        } //tp gives us the number of destinations that has to be covered by source s
    }
    for(int k=0; k<ewcopy[s]; k++) // Initialize the number of packets in each neighbouring nodes of source S to be zero
        for(int m=0; m<pp; m++)
            packet[nodeHavecopy[s][k]][m]=0;
    for(int i=0; i<N; i++) // Initialize the number of packets in each destinations, this is needed when the packets reaches last hop
        for(int m=0; m<PP; m++)
            packet[Destlistno[i]][m]=0;
    /*printf("\n Status of forwarders are......");//checking the status of neighbouring nodes of source S to be zero
     for(int k=0;k<ewcopy[s];k++)
     {  printf("\n");
         for(int m=0;m<pp;m++)
          printf("%d",packet[nodeHavecopy[s][k]][m]=0);}*/
    /*printf("\n tp here is %d",tp);
    for(int j=0;j<tp;j++){printf("\n");
        for(int i=0;i<Rewcopy[s];i++)
          printf("%f\t",Routdis[xf[j]][RnodeHavecopy[s][i]] );}*/
    for(int j=0; j<tp; j++)
        p[j]=0;//is used to store the size of forwarder which can cover a particular destination
    for(int j=0; j<tp; j++) // Determining the forwarding nodes from RnodeHavecopy which can cover each destination
        // from set DS and keep those nodes in a two dimensional array FSD, tp is the number of destinations among DS which has to be covered by source s
    {
        //printf("\n");//this loop is used to determine the forwarding nodes from RnodeHavecopy which can cover a destination stored in xf (in the order of 2)
        for(int i=0; i<Rewcopy[s]; i++)
        {
            if(Routdis[xf[j]][RnodeHavecopy[s][i]] !=99)
                FSD[j][p[j]]=RnodeHavecopy[s][i];//FSD is used to store those forwarding nodes which covers destination stored in xf[j]
            else
                FSD[j][p[j]]=99;
            //printf("\tFSD is %d",FSD[j][p[j]]);//checking the status of FSD
            p[j]++;
        }
    }
//printf("\n");
    for(int j=0; j<80; j++) // Make sure that the iterations should be such that at least one node of the FSD's should have an innovative packet
        for(int pkt=0; pkt<pp; pkt++) // Initial 'N' innovative packets to be present at least one node of the FSDs
            if(dpacket[0][pkt]==0 && (dpacket[1][pkt]==0 || dpacket[1][pkt]==78) && (dpacket[2][pkt]==0 || dpacket[2][pkt]==78) && (dpacket[3][pkt]==0 || dpacket[3][pkt]==78) ) // This is done for maximum number of 4 destinations
//we are actually transmitting packets until at least one destination is covered
            {
                count++;
                r=randomgeneration(seed); // Generates random number by calling function
                seed=seed+time(NULL);//different seed is used to generate random numbers
                int peace=0;
                for(int ik=1; ik<ew1copy[s]; ik++) //ew1copy has 2 to the power number of neighbouring nodes of source s
                    if(xcopy[s][ik-1]<r && r<=xcopy[s][ik]) // Checks where that random number falls in
                        peace=ik;//peace holds the slot of random number
                n1=peace;//n1 stores the slot of random number, in case if none of the conditions are matched (i.e. if n1=0) that means packet is not received by any of the neighboring nodes of s
                //printf("\n n1 is %d",n1);
                for(int k=0; k<ewcopy[s]; k++)
                    seedlistcopy[k]=0;//initialize seedlistcopy to be zero for each neighboring nodes of source s
                for(int k=ewcopy[s]-1; k>=0; k--)
                {
                    seedlistcopy[k]=n1%2;//update seedlistcopy, according to the value of n1 (you can check it by printing nodeHavecopy and s, present below)
                    n1=n1/2;
                }
                for(int r=0; r<ewcopy[s]; r++) //Status of packet reception on the neighboring nodes of S
                    if(seedlistcopy[r]==1)
                    {
                        packet[nodeHavecopy[s][r]][pkt]=1;
                        NPac[nodeHavecopy[s][r]]++;
                        // printf("\nPacket is received by neighbouring node %d of source %d",nodeHavecopy[s][r],s);
                    }
                for(int i=0; i<tp; i++) // for each destination i, we are going to find the status of dpackets
                {
                    //int dx=tp;
                    for(int j=0; j<Rewcopy[s]; j++)
                        if(FSD[i][j]!=99)//checking that if the forwarding node is present in FSD or not
                        {
                            //dx--;
                            //for(int t=0;t<pp;t++)
                            //{//if that particular forwarding node is in FSD and received the packet, we will update the dpacket
                            if(packet[FSD[i][j]][pkt]==1)
                                dpacket[i][pkt]=1;
                        }
                }
                //if(dx==tp){
                //for(int i=0;i<tp;i++)
                //for(int t=0;t<pp;t++)
                //dpacket[pkt][t]=88;} // This is used when the destination is unreachable and to not disturb the if condition
                // }
            }
//printf("\n");
    /*printf("\nStatus of forwarders after first if condition is............");printf("\n");
    for(int p=0;p<ewcopy[s];p++) //To check the status of the forwarder of source S
    {for(int f=0;f<pp;f++)
        printf("%d",packet[nodeHavecopy[s][p]][f]);
        printf("\n"); }*/
    /*printf("\n");
    printf("\nStatus of dpackets after first if condition is............");printf("\n");
            for(int k=0;k<tp;k++)
             {{for(int m=0;m<pp;m++)
              printf("%d",dpacket[k][m]);}
               printf("\n");}
        printf("\nNo.of transmission reqd. when at least one dpacket has atleast one innovative packets is %d",count);*/
    //printf("\n");
    for(int k=0; k<tp; k++) //Gives us the set of missing packets at the nodes of FSD's by mpacket and
        //number of missing packets by pstore and the number of packets received on nodes of FSD's by tt1
    {
        d=0;
        //t1[k]=0;
        for(int m=0; m<pp; m++)
        {
            if(dpacket[k][m]==1)
                t1[k]++;//tells about the number of packets present at each destination right now (t1[k] and tt1[k] are actually same)
            else
            {
                mpacket[k][d]=m;    //stores the position of the missing packets of destination k
                d++;
            }
        }
        pstore[k]=pp-t1[k];//tells about the number of missing packets at destination k
    }
    for(int k=0; k<tp; k++) //checking the status
    {
        tt1[k]=pp-pstore[k];
//printf("\nNumber of packets to be forwarded to destination %d is %d ",Destlistno[k],tt1[k]);
    }

    /*for(int k=0;k<N;k++) // Print out the missing packets at the destination
    {
        printf("\nMissing packet for destination %d is....",Destlistno[k]);
        for(int m=0;m<pstore[k];m++)
            printf("%d,",mpacket[k][m]);
    }*/

    for(int j=0; j<50000; j++) //Make sure that the iterations should make all the required nodes present in RnodeHavecopy[s] together should have N innovative packets
        if( tt1[0]!=pp || tt1[1]!= pp || tt1[2]!=pp || tt1[3]!=pp )//Make sure that all the required FSD's has 'N' innovative packets
        {
            count++;
            r=randomgeneration(seed);
            seed=seed+time(NULL);
            int peace=0;
            for(int ik=1; ik<ew1copy[s]; ik++)
                if(xcopy[s][ik-1]<r && r<=xcopy[s][ik]) // Checks where that random number falls in
                    peace=ik;
            n1=peace;
            //printf("\nn1 for second if is %d",n1);
            for(int k=0; k<ewcopy[s]; k++)
                seedlistcopy[k]=0;
            for(int k=ewcopy[s]-1; k>=0; k--)
            {
                seedlistcopy[k]=n1%2;
                n1=n1/2;
            }
            hptg=0;
            for(int p=0; p<tp; p++)
                aflag[p]=0;
            for(int j=0; j<ewcopy[s]; j++)
                hpack[j]=0;
            //this loop is used when packet reaches last hop and now the next neighbouring node is destination itself
            for(int j=0; j<ewcopy[s]; j++) //from among all the neighbouring nodes of source 'S'
                for(int i=0; i<N; i++) //checking for each destination among 'N' destinations
                    if(seedlistcopy[j]==1 && nodeHavecopy[s][j]==Destlistno[i])//if packet is received by jth neighbouring node and that node is one of the destination, put hpack[node] as 1 and increment hptg
                    {
                        hpack[j]=1;
                        hptg++;
                    }
            if(hptg!=0)//when neighbouring node of 'S' is among destinations
            {
                for(int i=0; i<ewcopy[s]; i++) //for each neighbouring node of s
                    for(int j=0; j<ewcopy[s]; j++) //for each neighbouring node of s
                        for(int k=0; k<ewcopy[nodeHavecopy[s][i]]; k++) //for each neighbouring node of neighbouring node of s
//if packet is received by the node which is the destination of 's', neighbour of 's' and also neighbour of neighbour of 's', then put hpack of that node whose neighbour is neighbour of 's' (as well as destination of s) to be 0
                            if(seedlistcopy[i]==1 && seedlistcopy[j]==1 && nodeHavecopy[s][j]==nodeHavecopy[nodeHavecopy[s][i]][k])
                                hpack[i]=0;
            }
            for(int r=0; r<ewcopy[s]; r++) //checks in which neighboring node, packets reached in
                if(seedlistcopy[r]==1)//if packet is reached in the r^th neighboring node, go inside the loop
                {
//this loop is used to update packet[][], NPac[], dpacket[][],c1[],tt1[],zq[] to be once, i.e. the node which is the destination and neighbour of 's' simultaneously
                    for(int k=0; k<Rewcopy[s]; k++) //from out of all the actual forwarders which are stored in an array Rewcopy[s]
                        if(nodeHavecopy[s][r]==RnodeHavecopy[s][k] && hpack[r]==1)//check if that neighboring node which has received packet is the part of RnodeHavecopy or not, if yes than move forward
                        {
                            for(int p=0; p<tp; p++) //for each individual destination....
                                if(c1[p]<pstore[p] && FSD[p][k]!=99 && aflag[p]==0)//if the no. of missing packets for p^th destn is less than pstore[p] and k^th RnodeHavecopy should not be 99
                                {
                                    packet[RnodeHavecopy[s][k]][mpacket[p][zq[p]]]=1;//fill up the zq^th missing packet of the actual forwarding nodes RnodeHavecopy(actually nodeHavecopy[s][r] is same as RnodeHavecopy)
                                    //printf("\nPacket is received by neighboring node %d",nodeHavecopy[s][r]);
                                    NPac[RnodeHavecopy[s][k]]++;//this step is needed to check the number of packets
                                    dpacket[p][mpacket[p][zq[p]]]=1;//fill up the zq^th missing packet of p^th destination
                                    c1[p]++;
                                    tt1[p]++;
                                    zq[p]++;//increment this for further modifications
                                    aflag[p]=99;//so that the packet of neighboring node is updated only once
                                }
                        }
                }
            for(int r=0; r<ewcopy[s]; r++) //checks in which neighboring node, packets reached in
                if(seedlistcopy[r]==1)//if packet is reached in the r^th neighboring node, go inside the loop
                {
//this loop is used to update packet[][], NPac[], dpacket[][],c1[],tt1[],zq[] to be once, i.e. the node which is the neighbour of 's' and whose neighbour is destination
                    for(int k=0; k<Rewcopy[s]; k++) //from out of all the actual forwarders which are stored in an array Rewcopy[s]
                        if(nodeHavecopy[s][r]==RnodeHavecopy[s][k])//check if that neighboring node which has received packet is the part of RnodeHavecopy or not, if yes than move forward
                        {
                            for(int p=0; p<tp; p++) //for each individual destination....
                                if(c1[p]<pstore[p] && FSD[p][k]!=99 && aflag[p]==0)//if the no. of missing packets for p^th destn is less than pstore[p] and k^th RnodeHavecopy should not be 99
                                {
                                    //printf("\nSecond type of packet reception...");
                                    packet[RnodeHavecopy[s][k]][mpacket[p][zq[p]]]=1;//fill up the zq^th missing packet of the actual forwarding nodes RnodeHavecopy(actually nodeHavecopy[s][r] is same as RnodeHavecopy)
                                    //printf("\nPacket is received by neighboring node %d",nodeHavecopy[s][r]);
                                    NPac[RnodeHavecopy[s][k]]++;//this step is needed to check the number of packets
                                    dpacket[p][mpacket[p][zq[p]]]=1;//fill up the zq^th missing packet of p^th destination
                                    c1[p]++;
                                    tt1[p]++;
                                    zq[p]++;//increment this for further modifications
                                    aflag[p]=99;//so that the packet of neighboring node is updated only once
                                }
                        }
                }
            //printf("\n %d destination ka Cr is %d, tr is %d, zq is %d",r, c[r],tt1[r],zq[r]);
        }
//for(int i=0;i<tp;i++)
    //printf("\nTotal number of packets received at the destination %d is %d",i,tt1[i]);
    /*printf("\n");
    for(int k=0;k<2;k++)//Prints out the status of the destinations and hope fully we should have all the 'N' innovative packets at the destinations
      {{for(int m=0;m<PP;m++)
      printf("%d",packet[k][m]);}
      printf("\n");}*/

    //count2=count-count1;// Determines the mean number of transmissions required to transmit a batch
    //count1=count;
    //float mean = count2/PP;
    // mean2=mean2+mean;
    //printf("\nMean number of transmissions required to transmit %d batch is %f",s+1,mean);
    // printf("\nMean number of transmissions required to transmit a batch to both the destinations: %f",mean2/BB);
    //printf("\n");
//printf("\nNumber of transmissions after second if condition is %d",count);
    /*printf("\nStatus of forwarders after second if condition is............");    //printf("\n");
     for(int p=0;p<Rewcopy[s];p++) //To check the status of the forwarder of source S
    {   printf("\nForwarding Node is %d\n",RnodeHavecopy[s][p]);
        for(int f=0;f<pp;f++)
        printf("%d",packet[RnodeHavecopy[s][p]][f]);
    }*/
    /*printf("\n");
    printf("\nStatus of dpackets after second if condition are......\n");
       for(int k=0;k<tp;k++)
       {{for(int m=0;m<pp;m++)
      printf("%d",dpacket[k][m]);}
          printf("\n");}*/
    n=des;//des is stored in 'n'
    for(int r=N-1; r>=0; r--)
    {
        //this is used to store des in an array destnbinary[]
        destnbinary[r]=n%2;
        n=n/2;//it stores the destination des in a binary form, ex if des=6, then destnbinary[0]=1, destnbinary[1]=1, destnbinary[2]=0
    }
    for(int r=0; r<N; r++)
        for(int t=0; t<Rewcopy[s]; t++)
        {
            if(RnodeHavecopy[s][t]==Destlistno[r])//if the forwarding node is the destination of the DS, make that destination reachable by making destnbinary as 0
            {
                destnbinary[r]=0;
                //printf("\nNumber of packets present in destination node %d is %d",RnodeHavecopy[s][t],NPac[RnodeHavecopy[s][t]]);
            }
        }
    for(int i=0; i<N; i++)
        if(NPac[Destlistno[i]]>=PP)
            Ncheck++;// Ncheck==N signifies that all destinations of DS will receive 'N' packets (destinations may be away from the neighbouring nodes)
//printf("\nNcheck is %d",Ncheck);
    for(int r=N-1; r>=0; r--)
    {
        //this loop is used to know whether all the destinations of a particular source node s is reached or not
        if(destnbinary[r]==1)
            destnunserved=destnunserved+pow(2,N-1-r);
    }
//printf("\nDestination unserved for source %d is %d",s,destnunserved);
    /*printf("\nNpac status are....\n");
    for(int i=0;i<35;i++)
    printf("%d,",NPac[i]);*/
    if(destnunserved==des && Ncheck!=N)//if none of the destination of s is reached, call Fselection to use forwarding nodes
    {
        Fselection(s,pp,des,packet,xcopy,ewcopy,ew1copy,nodeHavecopy,ppackrqd);
        fselectno++;
    }
//..........................................................//..................................................//......................................................//....................................//
    if((destnunserved!=0 && fselectno==0) || (Ncheck!=N && fselectno==0))//if some of the destinations are reached (generally happens in the last hop nodes), go inside this loop
    {
        //printf("\nSOURCE HERE IS %d and DES is %d",s,des);
        int pf=0;
        int ndf=0;
        int destuns=0;
        int npf,nndf,ac,flag,maxnb,Ltx;//ac is used to settle NoDRnodeHavecopy in ascending order
        //pf is used to show the number of destinations reached directly from source
        //ndf shows the number of forwarders which may or may not be the destination, but they do have packets which has to be forwarded to the destination nodes
        for(int i=0; i<N; i++)
            cDestlistno[i]=Destlistno[i];//cDestlistno stores the destinations
        for(int r=0; r<N; r++)
            for(int t=0; t<Rewcopy[s]; t++)
                if(RnodeHavecopy[s][t]==Destlistno[r])
                {
                    DRnodeHavecopy[pf]=RnodeHavecopy[s][t];//DRnodeHavecopy stores the destinations directly reachable from source s and pf gives the size of DRnodeHavecopy
                    //printf("\nDRnodeHavecopy is %d",DRnodeHavecopy[pf]);
                    pf++;
                }
        for(int i=0; i<N; i++) //this step is used for the case when some of the destinations are not in one hop but are away, keeping one hop destinations as 99
            for(int j=0; j<pf; j++)
                if(DRnodeHavecopy[j]==cDestlistno[i])
                    cDestlistno[i]=99;
        for(int i=0; i<N; i++) //this step will put the remaining destination into DRnodeHavecopy (which are more than one hop away from source)
            if(cDestlistno[i]!=99)
            {
                DRnodeHavecopy[pf]=cDestlistno[i];
                pf++;
            }
        //for(int i=0;i<pf;i++)
        // printf("\nDRnodeHavecopy: %d",DRnodeHavecopy[i]);
        for(int i=0; i<pf; i++) //just put DRnodeHavecopy to mDRnodeHavecopy for further purpose
            mDRnodeHavecopy[i]=DRnodeHavecopy[i];
        for(int t=0; t<Rewcopy[s]; t++) //in this step we are putting actual forwarders of source s i.e. RnodeHavecopy into NoDRnodeHavecopy
            NoDRnodeHavecopy[t]=RnodeHavecopy[s][t];
        for(int r=0; r<pf; r++) //and if that node of RnodeHavecopy is present in DRnodeHavecopy, then replacing it by 99
            for(int t=0; t<Rewcopy[s]; t++)
                if(NoDRnodeHavecopy[t]==DRnodeHavecopy[r])
                    NoDRnodeHavecopy[t]=99;
        for(int i=0; i<Rewcopy[s]; i++) //arranging NoDRnodeHavecopy in ascending order
            for(int j=i+1; j<Rewcopy[s]; j++)
                if(NoDRnodeHavecopy[i]>NoDRnodeHavecopy[j])
                {
                    ac=NoDRnodeHavecopy[i];
                    NoDRnodeHavecopy[i]=NoDRnodeHavecopy[j];
                    NoDRnodeHavecopy[j]=ac;
                }
        //for(int t=0;t<Rewcopy[s];t++)
        //printf("\nNoDRnodeHavecopy is %d",NoDRnodeHavecopy[t]);
        for(int t=0; t<Rewcopy[s]; t++) //size of NoDRnodeHavecopy is given by ndf
            if(NoDRnodeHavecopy[t]!=99)
                ndf++;
        for(int i=0; i<pf; i++) //this step is used to store the nodes in NoDRnodeHavecopy which are acting both as the forwarder and the destination
        {
            Ltx=DRnodeHavecopy[i];
            flag=0;
            for(int j=0; j<ewcopy[Ltx]; j++)
                for(int k=0; k<pf; k++)
                    if(nodeHavecopy[Ltx][j]==DRnodeHavecopy[k] && NPac[DRnodeHavecopy[k]] > pp)
                        flag++;
            if(flag!=0)
            {
                NoDRnodeHavecopy[ndf]=Ltx;//that means a node is present both at DRnodeHavecopy and NoDRnodeHavecopy
                ndf++;
            }
        }
        //for(int t=0;t<Rewcopy[s];t++)
        //printf("\nNoDRnodeHavecopy is %d",NoDRnodeHavecopy[t]);
        for(int i=0; i<pf; i++)
        {
            pacdcount[i]=0;
            cg[i]=0;
            mcg[i]=0;
        }
        //for(int i=0;i<pf;i++)
        //printf("\nDRnodeHavecopy is %d",DRnodeHavecopy[i]);
        for(int i=0; i<pf; i++) //this stores the number of packets received and missing packets at different destinations i.e. DRnodeHavecopy
            for(int j=0; j<pp; j++)
            {
                if(packet[DRnodeHavecopy[i]][j]==1)
                    pacdcount[i]++;
                else
                {
                    missingpac[DRnodeHavecopy[i]][cg[i]]=j;
                    //printf("\nMissing packet for %d is %d",DRnodeHavecopy[i],j);
                    cg[i]++;
                }
            }
        for(int i=0; i<pf; i++)
            if(cg[i]==0 || NPac[DRnodeHavecopy[i]]>=pp)//if no packets are missing than put that DRnodeHavecopy as 99
                DRnodeHavecopy[i]=99;
        for(int i=0; i<pf; i++) //arranging DRnodeHavecopy in ascending order so that the node which is replace by 99 should be no use further (because it has no missing packets)
            for(int j=i+1; j<pf; j++)
                if(DRnodeHavecopy[i]>DRnodeHavecopy[j])
                {
                    ac=DRnodeHavecopy[i];
                    DRnodeHavecopy[i]=DRnodeHavecopy[j];
                    DRnodeHavecopy[j]=ac;
                }
        npf=pf;
        for(int i=0; i<npf; i++) //we store only those nodes which has at least 1 missing packet and here pf would give us the actual number of those nodes
            if(DRnodeHavecopy[i]==99)
                pf--;
        for(int j=0; j<pf; j++) //this step stores the number of packets needed in the destinations, destination is DRnodeHavecopy and number of packets are given by mcg
            for(int i=0; i<npf; i++) //**Please note that the pf, DRnodeHavecopy and mcg is modified now(according to the missing packets)
                if(mDRnodeHavecopy[i]==DRnodeHavecopy[j])
                    mcg[j]=cg[i];
        /*for(int i=0;i<pf;i++)//prints out the missing packets just for confirmation
             {
               printf("\nMissing packets for %d is......\n",DRnodeHavecopy[i]);
               for(int j=0;j<mcg[i];j++)
               printf("%d,",missingpac[DRnodeHavecopy[i]][j]);
             }*/
        for(int r=0; r<N; r++) //this step give us the destinations to be covered by the nodes of NoDRnodeHavecopy
            for(int j=0; j<pf; j++)
                if(DRnodeHavecopy[j]==Destlistno[r])
                    destuns=destuns+pow(2,N-1-r);//destuns gives us the destinations to be covered by the nodes of NoDRnodeHavecopy
        //printf("\ndestuns is %d",destuns);
        /*for(int i=0;i<npf;i++)//checking how many destinations has received full number of packets, and increasing Ncheck by 1 accordingly
            if(pacdcount[i]==pp)
            Ncheck++;*/
        for(int i=0; i<ndf; i++) //this step is used to initialize the number of packets present in the nodes of NoDRnodeHavecopy as 0
            hd[i]=0;
        for(int i=0; i<ndf; i++) //nodes of NoDRnodeHavecopy which has packets with them is given by Recpacket and the number of packets present is given by hd[i]
            for(int j=0; j<pp; j++)
                if(packet[NoDRnodeHavecopy[i]][j]==1)
                {
                    Recpacket[NoDRnodeHavecopy[i]][hd[i]]=j;
                    //printf("\nRecpacket for %d is %d",NoDRnodeHavecopy[i],Recpacket[i][hd[i]]);
                    hd[i]++;
                }
        for(int i=0; i<ndf; i++)
            mNoDRnodeHavecopy[i]=NoDRnodeHavecopy[i];
        for(int i=0; i<ndf; i++) //if the node of NoDRnodeHavecopy has no packets received then putting that node as 99
            if(hd[i]==0)
                NoDRnodeHavecopy[i]=99;
        for(int i=0; i<ndf; i++) //arranging nodes of NoDRnodeHavecopy so that the nodes without packet is eliminated(i.e. replaced by 99)
            for(int j=i+1; j<ndf; j++)
                if(NoDRnodeHavecopy[i]>NoDRnodeHavecopy[j])
                {
                    ac=NoDRnodeHavecopy[i];
                    NoDRnodeHavecopy[i]=NoDRnodeHavecopy[j];
                    NoDRnodeHavecopy[j]=ac;
                }
        nndf=ndf;
        for(int i=0; i<nndf; i++) //we store only those nodes which has at least 1 received packet and here ndf would give us the actual number of those nodes
            if(NoDRnodeHavecopy[i]==99)
                ndf--;
        for(int j=0; j<ndf; j++) //this step stores the number of packets present in the nodes of NoDRnodeHavecopy
            for(int i=0; i<nndf; i++)
                if(mNoDRnodeHavecopy[i]==NoDRnodeHavecopy[j])
                    hhd[j]=hd[i];
        /*for(int i=0;i<ndf;i++)//used for checking purpose
           {printf("\nPackets Present at %d is .......\n",NoDRnodeHavecopy[i]);
           for(int j=0;j<hhd[i];j++)
              printf("%d,",Recpacket[NoDRnodeHavecopy[i]][j]);}
              printf("\nNoDRnodeHavecopies are ......\n");
              for(int i=0;i<ndf;i++)
              printf("%d\t",NoDRnodeHavecopy[i]);
              printf("\nDRnodeHavecopies are ......\n");
              for(int i=0;i<pf;i++)
           printf("%d\t",DRnodeHavecopy[i]);
           printf("\nWith number of packets still to be given to destinations are.....\n");
               for(int i=0;i<pf;i++)
               printf("%d\t",mcg[i]);*/
        if(pf!=0 && ndf!=0)
        {
            nmb=destuns;
            for(int i=0; i<N; i++)
            {
                dbinarymb[i]=nmb%2;
                nmb=nmb/2;
            }
            minsummb=99;
            routecostmb=99;
            for(int r=0; r<ndf; r++)
            {
                nodemb1=NoDRnodeHavecopy[r];
                for(int t=destuns; t>0; t--)
                {
                    n=t;//here for ex: if DS=(5,6,7), then if t=6, that means we are talking about DSS=(5,6) and so on....
                    minmb=99;
                    qtotmb=55;
//printf("\nNode is %d and destination to cover is %d",nodemb1,t);
                    for(int k=0; k<N; k++)
                        desservedmb[k]=99;
                    valuemb=Routdis[t][nodemb1];
//printf("\nvaluemb is %f",valuemb);
//printf("\n");
                    flagmb=1;
                    for(int p=0; p<N; p++)
                    {
                        tbinarymb[p]=n%2;
                        n=n/2;
                    }
                    if(valuemb<99)
                    {
                        q=0;
                        minmb=valuemb;
                        onodemb[q]=nodemb1;
                        odesmb[q]=t;
                        q++;
                        for(int l=0; l<N; l++)
                            desservedmb[l]=tbinarymb[l];
                    }
                    desunservedmb=0;
                    for(int p=N-1; p>=0; p--)
                    {
                        if(desservedmb[p]==0 && dbinarymb[p]==1)
                            desunservedmb=desunservedmb+pow(2,p);
                    }
                    addmb=0;
                    if(desunservedmb!=0)
                    {
                        addmb=99;
                        for(int p=0; p<ndf; p++)
                        {
                            nodemb=NoDRnodeHavecopy[p];
                            if(addmb> Routdis[desunservedmb][nodemb])
                            {
                                addmb=Routdis[desunservedmb][nodemb];
                                onodemb[q]=nodemb;
                                odesmb[q]=desunservedmb;
                            }
                        }
                        q++;
                    }
                    qtotmb=q;
                    summb=minmb+addmb;
                    if(summb<minsummb)
                    {
                        minsummb=summb;
                        for(int l=0; l<qtotmb; l++)
                        {
                            copynodemb[l]=onodemb[l];
                            copydesmb[l]=odesmb[l];
                        }
                        tempmb=qtotmb;
                    }
                }
                if(minsummb<routecostmb)
                {
                    routecostmb=minsummb;
                    for(int p=0; p<tempmb; p++)
                    {
                        optsetmb[p]=copynodemb[p];
                        optdesmb[p]=copydesmb[p];
                    }
                    countermb=tempmb;
                }
            }
            for(int j=0; j<countermb; j++)
            {
                //printf("\n");
                storeoptsetmb[j]=optsetmb[j];//storeoptsetmb covers forwarders and storeoptdesmb covers forwarders corresponding destinations
                storeoptdesmb[j]=optdesmb[j];
                //printf("\n Forwarder chosen is %d \n To cover destination set %d",storeoptsetmb[j],storeoptdesmb[j]);
            }
            int adcount[10],ad,ac1,adj,cb,fd[10],freqd[10],dfreqd[10];
            for(int k=0; k<countermb; k++)
                adcount[k]=0;//gives us the number of destinations to be covered by each storeoptsetmb
            for(int i=0; i<countermb; i++) //this loop will give us the number of destinations to be covered by each storeoptsetmb to decide which forwarding node to be kept first to transmit more packets
            {
                fd[i]=i;
                ad=storeoptdesmb[i];
                for(int j=0; j<N; j++)
                {
                    adj=ad%2;
                    if(adj==1)
                        adcount[i]++;
                    ad=ad/2;
                }
            }
            for(int i=0; i<countermb; i++) //this loop will interchange the fd's value, the forwarder which can reach maximum destinations will be in fd[0] and so on..
                for(int j=i+1; j<countermb; j++)
                    if(adcount[i]<adcount[j])
                    {
                        ac1=fd[i];
                        fd[i]=fd[j];
                        fd[j]=ac1;
                    }
            for(int i=0; i<countermb; i++)
            {
                freqd[i]=storeoptsetmb[fd[i]];//freqd will store forwarder and dfreqd will store its corresponding destination set
                //printf("\nForwarder freqd is %d",freqd[i]);
                dfreqd[i]=storeoptdesmb[fd[i]];
                //printf("\nCovering destination dfreqd is %d",dfreqd[i]);
            }
            if(countermb<ndf)//this is used when the countermb shows only one forwarder after making decision but we does need
                //second or more forwarder to cover destination set, that extra forwarder is given by freqd[[cb]
            {
                cb=countermb;
                for(int i=0; i<ndf; i++)
                    for(int j=0; j<countermb; j++)
                        if(NoDRnodeHavecopy[i]!=freqd[j])
                        {
                            freqd[cb]=NoDRnodeHavecopy[i];
                            cb++;
                        }
                countermb=cb;
            }
            for(int i=1; i<ndf; i++) //this loop is used to provide the extra forwarder node and its particular destination set
                dfreqd[i]=0;
            for(int i=1; i<ndf; i++)
                for(int p=0; p<N; p++)
                    for(int k=0; k<ewcopy[freqd[i]]; k++)
                        for(int q=0; q<pf; q++)
                            if(nodeHavecopy[freqd[i]][k]==Destlistno[p] && nodeHavecopy[freqd[i]][k]==DRnodeHavecopy[q])
                                dfreqd[i]=dfreqd[i]+pow(2,N-1-p);//this step will give the destination set to be covered by extra forwarding node
            //printf("\nFinally countermb is %d",countermb);
            if(countermb==1)//if there is only one forwarder which has rest of the remaining packets to transfer. We will go through the following lines
            {
                maxnb=0;
                for(int i=0; i<pf; i++)
                    if(maxnb<=mcg[i])
                        maxnb=mcg[i];//mcg is used for determining the number of packets reqd. in the destinations (i.e. DRnodeHavecopy)
                for(int i=0; i<pf; i++)
                    for(int j=0; j<maxnb; j++)
                        dpacketmb[i][j]=0;
                for(int i=0; i<pf; i++)
                    for(int j=maxnb-1; j>=mcg[i]; j--)
                        dpacketmb[i][j]=1;
                //printf("\nStatus of dpacketmb are.......\n");
                /*for(int i=0;i<pf;i++)
                {   printf("\n");
                    for(int j=0;j<maxnb;j++)
                    printf("%d",dpacketmb[i][j]);
                }*/
                Txfunction (storeoptsetmb[0],maxnb,storeoptdesmb[0],dpacketmb,xcopy,ewcopy,ew1copy,nodeHavecopy,mcg);
            }
        }
    }
//..........................................................//..................................................//......................................................//....................................//
//printf("\nNcheck value is %d",Ncheck);
    if(destnunserved==0 && Ncheck==N)
    {
        //int kp=0;//this loop is used to return the count value after going through the following steps
        /*for(int i=N-1;i>=0;i--)
            if(At[i]==1)
        {
            Tocoverdes[kp]=Destlistno[N-i-1];//stores the destination which is covered by s in an array Tocoverdes[]
            destpkts[kp]= destpkts[kp]+pp;
            //printf("\nDestination to be covered by source %d is %d\n",s,Tocoverdes[kp]);
            kp++;
        }*/
//printf("\nDestinations to be covered by source %d is.....\n",s);
//for(int i=0;i<kp;i++)
        // printf("%d\t",Tocoverdes[i]);
        //for(int j=0;j<tp;j++)//this loop is used to add up the total number of packets for all the destinations of DS which has been covered
        for(int i=0; i<N; i++)
            // if(Destlistno[i]==Tocoverdes[j])
            destpkts[i]=PP;
        //for(int i=0;i<N;i++)
        //printf("\nWith number of packets %d\n",destpkts[i]);
        if( (destpkts[0]>=pnum) && (destpkts[1]>=pnum) && (destpkts[2]>=pnum) && (destpkts[3]>=pnum) )//if all the destinations of DS has received 'N' innovative packets, return count
        {
            //printf("\n destpkts[0] is %d \n destpkts[1] is %d \n destpkts[2] is %d \n destpkts[3] is %d",destpkts[0],destpkts[1],destpkts[2],destpkts[3]);
            Sign=N;
            //printf("\nTotal number of destination having N innovative packets are %d\n",Sign);
        }
    }
    if(Sign==N)
        return count;
//float count1=count/PP;
//printf("\n Mean number of transmitting whole batch is %f",count1);
}
int Fselection(int s, int pac,int d,int ppacket[5][1000],float xxcopy[30][512], int eewcopy[], int eew1copy[],int nnodeHavecopy[30][9],int fpackrqd[])
{
    int n,k1[35],m,destcheck,counter,dbinary[10],dtocover[10],copydes[10],copynode[10],checktocover[10];
//dbinary[N] is used to check the destinations which is to be covered by source s
//dtocover[N] and checktocover[10] is used to crosscheck the destinations to be covered by FSS
//destcheck is used to check the subset of FS which together covers DS (if destcheck==0, DS is covered)
//copydes[i] is used to store the DS(in whole number form) which has to be covered by copynode[i]
    int desserved[10],desunserved,optset[10],optdes[10],qtot,total,flag,tbinary[10],onode[10],odes[10],node,node12,temp,q,fza;
    float min,sum=0,routecost=99,value,add,minsum;
//int fRnodeHavecopy[40][9];
    int nofpa[65];//stores the number of packets to be forwarded to the destination subset DS
    int flag1,flag2;
    int sw[65];
    int dcounter[10];//dcounter stores the actual size of forwarders and its corresponding DS
    int dspacket[5][1000];//used to store the number of packets present/absent for a particular destination
    int checkdspacket[5][1000];
    int checkfarray[65][5];
    int fordes[10];//is used to store forwarders in whole number form
    int xcheck[10];//is used to store forwarders in binary form
    int Rcheckarray[65][5];//keeps the number of nodes from the forwarder of S which together covers DS
    int NRcheckarray[65][5];//gives missing nodes from FS while looking at a particular tat
    int kcheck[10];//shows the number of forwarders of FS present in a particular tat (tat is the subset of FS which together covers DS)
    int storeoptset[10][10];
    int storeoptdes[10][10];
    int pactotransfer[35][5];
    int cdestn[35][5];
    int dtn[35][5];
    int nofzeros[5];
    int pktrqd[5];
    int sdp[5][5];
    int see[10];
    int checkit[10];
    int mydes[10];
    int tocoverdes[5][5];
    int packD[40];
    int check1[10];
    int bv[40];
    int sedes[6][20];
    int sepac[6][20];
    int seforw[10][20];
    int bbv[40];
    int er,dp;
    int selectivepp[5];
    int selectivesource[5];
    int selectivedes[5];
//printf("\nHi we are in Fselection");
    /*printf("\nStatus of forwarders in Felection is............"); printf("\n");
     for(int p=0;p<eewcopy[s];p++) //To check the status of the forwarder of source S
    {for(int f=0;f<pac;f++)
        printf("%d",ppacket[nnodeHavecopy[s][p]][f]);
        printf("\n"); }*/
    int dj=d;
    int tj=0;
    for(int i=N-1; i>=0; i--)
    {
        checkit[i]=dj%2;
        dj=dj/2;
    }
    for(int i=N-1; i>=0; i--)
        if(checkit[i]==1)
            tj++;
    int bx=0;
    for(int i=0; i<N; i++)
    {
        if(checkit[i]==1)
        {
            mydes[bx]=Destlistno[i];//used when the sepac is modified for forwarding to the sedes of a particular seforw
            bx++;
        }
    }
    /* fza=0;
     for(int i=0;i<eewcopy[s];i++)
      for(int k=0;k<eewcopy[s];k++)
      if(nnodeHavecopy[s][i]==Fsetno[s][d][k])
     {
         fRnodeHavecopy[s][fza]=nnodeHavecopy[s][i];
         fza++;
     }*/
    //for(int i=0;i<bx;i++)
    //printf("\nmydes is %d",mydes[i]);
    for(int r=0; r<10; r++) //optset,onode and copynode are used for making decisions among different subsets of FS which together can cover all the destinations
    {
        optset[r]=99;
        onode[r]=99;
        copynode[r]=99;
    }
    min=99;
    minsum=99;
    sum=0;
    n=d;
    for(int r=N-1; r>=0; r--)
    {
        dbinary[r]=n%2;//is used to determine the destinations which has to be covered
        //dtocover[r]=n%2;
        //ssdesbinary[r]=n%2;
        n=n/2;
    }
    int t=0;
    int tat=0;
    for(int z=1; z<eew1copy[s]; z++) //finding possible subsets of FS which together can cover all the DS, keeping those subsets on Rcheckarray and their size on kcheck
        //for(int z=eew1copy[s]-1;z>=0;z--)
    {
        //printf("\n");
        n=d;
        destcheck=0;
        for(int r=0; r<eewcopy[s]; r++)
            xcheck[r]=0;
        for(int r=N-1; r>=0; r--)
        {
            dtocover[r]=n%2;//used to determine the selected destination d in binary form
            n=n/2;
        }
        m=z;
        //for(int r=eewcopy[s]-1;r>=0;r--)
        for(int r=0; r<eewcopy[s]; r++)
        {
            xcheck[r]=m%2;//used to determine the combination of FS in binary form, ex if m=1, xcheck[]=(001), m=3, xcheck=(011) and so on...
            //printf("%d",xcheck[r]);
            m=m/2;
        }
        k1[m]=0;
        for(int p=0; p<eewcopy[s]; p++)
            // for(int p=eewcopy[s]-1;p>=0;p--)
        {
            if(xcheck[p]==1)
            {
                fordes[k1[m]]=nnodeHavecopy[s][p];//fordes keeps the nodes in whole number form, according to xcheck
                // printf("\t%d",fordes[k1[s]]);
                k1[m]++;
            }
        }
        for(int j=0; j<k1[m]; j++)
        {
            checkfarray[t][j]=fordes[j];//transfer nodes from fordes to checkfarray
            //printf("%d\t",checkfarray[t][j]);
        }
        for(int l=d; l>=1; l--) //determines that whether the nodes present on this subset stored in checkfarray covers all destinations or not
            for(int j=0; j<k1[m]; j++)
                if(Routdis[l][checkfarray[t][j]]<99)
                {
                    n=l;
                    for(int r=N-1; r>=0; r--) //this helps us to check the status of dtocover in binary form
                    {
                        checktocover[r]=n%2;
                        if(checktocover[r]==1)
                            dtocover[r]=0;
                        n=n/2;
                    }
                }
        for(int r=N-1; r>=0; r--)
        {
            if(dtocover[r]==1)
                destcheck=destcheck+pow(2,N-1-r);
        }
        //printf("in this case destcheck is = %d",destcheck);
        if(destcheck==0)//this tells us that the subset covers all the destination
        {
            kcheck[tat]=k1[m];
            for(int j=0; j<k1[m]; j++)
                Rcheckarray[tat][j]=checkfarray[t][j];//Rcheckarray stores the possible combinations of FS which together covers all the destinations, kcheck tells us about the size of that combination
            //kcheck[tat]=k1[m];
        }
        //printf("\n");
        if(destcheck==0)
        {
            //for(int j=0;j<k1[m];j++)
            //printf("%d\t",Rcheckarray[tat][j]);
            //printf("\n");
            //printf("and kcheck is %d",kcheck[tat]);
            tat++;
        }
        t++;
    }
    //printf("\nValue of tat is %d",tat);
//for(int y=0;y<tat;y++)
    //printf("\nNumber of forwarder is %d",kcheck[y]);
    for(int y=0; y<tat; y++)
    {
        //printf("\nFor a new combination of FSS which together covers DS");//for all possible combinations of FS, which together cover DS, we are making decisions such that the overall cost to cover DS is minimum
        minsum=99;
        routecost=99;
        for(int r=0; r<kcheck[y]; r++)
        {
//printf("Hi everyone");
            node12=Rcheckarray[y][r];
//printf("\nNode is %d",node);
            for(int t=d; t>0; t--)
            {
                n=t;//here for ex: if DS=(5,6,7), then if t=6, that means we are talking about DSS=(5,6) and so on....
                min=99;
                qtot=55;
                for(int k=0; k<N; k++)
                    desserved[k]=99;//desserved is used to find out the reachable destinations which is further used to determine unserved destinations
                value=Routdis[t][node12];
                flag=1;
                for(int p=N-1; p>=0; p--)
                {
                    tbinary[p]=n%2;
                    n=n/2;
                    if(tbinary[p]==1 && dbinary[p]==0)
                        flag=0;
                }
//printf("\nflag=%d,value=%f,min=%f",flag,value,min);
                if(flag==0)
                    continue;
                else
                {
                    if(value<99)
                    {
                        //printf("\nsince flag=1");
                        q=0;
                        min=value;
                        onode[q]=node12;
                        odes[q]=t;
                        q++;
                        for(int l=0; l<N; l++)
                            desserved[l]=tbinary[l];
                    }
                    desunserved=0;
                    for(int p=N-1; p>=0; p--)
                    {
                        if(desserved[p]==0 && dbinary[p]==1)
                            desunserved=desunserved+pow(2,N-p-1);
                    }
//printf("\ndesunserved=%d,s=%d",desunserved,s);
                    add=0;
                    if(desunserved!=0)
                    {
                        add=99;
                        for(int p=0; p<kcheck[y]; p++)
                        {
                            node=Rcheckarray[y][p];
                            if(add> Routdis[desunserved][node])
                            {
                                add=Routdis[desunserved][node];
                                onode[q]=node;
                                odes[q]=desunserved;
                            }
                        }
                        q++;
                    }
                    qtot=q;
                    sum=min+add;
                    //printf("\nminsum=%f,sum=%f,add=%f",minsum,sum,add);
                    if(sum<minsum)
                    {
                        //printf("\nsum=%f",sum);
                        minsum=sum;
                        for(int l=0; l<qtot; l++)
                        {
                            copynode[l]=onode[l];
                            copydes[l]=odes[l];
                        }
                        temp=qtot;
                        //printf("temp=%d",temp);
                    }
                }
            };
            if(minsum<routecost)
            {
                routecost=minsum;
                for(int p=0; p<temp; p++)
                {
                    optset[p]=copynode[p];
                    optdes[p]=copydes[p];
                }
                counter=temp;
//printf("counter=%d",counter);
            }
        }
        dcounter[y]=counter;//dcounter stores the actual size of forwarders and its corresponding DS, where y tells about one particular combination of FS which together cover DS
//printf("\n For y= %d\n dcounter is %d",y,dcounter[y]);
        for(int j=0; j<counter; j++)
        {
            //printf("\n");
            storeoptset[y][j]=optset[j];//storeoptset covers forwarders and storeoptdes covers forwarders corresponding destinations
            storeoptdes[y][j]=optdes[j];
            //printf("\n Forwarder chosen is %d \n To cover destination set %d",storeoptset[y][j],storeoptdes[y][j]);
        }
    }
//printf("\nvalue of tat is = %d",tat);
    for(int t=0; t<tat; t++) //is needed to store the number of packets that are present in each possible combination of FS which together covers DS
    {
        sw[t]=0;
        nofpa[t]=0;
    }
    for(int t=0; t<tat; t++) //t is for possible combinations to cover DS
    {
        for(int k=0; k<eewcopy[s]; k++) //determining the missing nodes from the forwarders of source S (nodeHave) and storing them into an array NRcheckarray
        {
            flag1=0;
            for(int m=0; m<kcheck[t]; m++)
            {
                if(nnodeHavecopy[s][k]==Rcheckarray[t][m])
                    flag1++;
            }
            if(flag1==0)
            {
                NRcheckarray[t][sw[t]]=nnodeHavecopy[s][k];//NRcheckarray has nodes from FS of S, which is not present in Rcheckarray of a particular tat(a particular subset of FS which together covers DS)
                sw[t]++;//gives size of NRcheckarray
            }
        }
    }
    for(int t=0; t<tat; t++) //tat is for possible combinations to cover DS
    {
        //this loop finds out the exact number of packets present in a particular combination(tat)
        for(int pk=0; pk<pac; pk++) //for each packet pk of pac
        {
            int flag1=0;
            for(int b=0; b<sw[t]; b++)
            {
                if(ppacket[NRcheckarray[t][b]][pk] != 0 )//if the packet is absent at the node NRcheckarray, enable flag1
                    continue;
                else
                    flag1++;
            }
            if(flag1==sw[t])//if flag1 is equal to sw[t], check weather that particular packet pk is present in Rcheckarray node or not and modify nofpa accordingly
            {
                int flag2=0;
                for(int i=0; i<kcheck[t]; i++)
                {
                    if(ppacket[Rcheckarray[t][i]][pk] != 0)
                        continue;
                    else
                        flag2++;
                }
                if(flag2==0)//this means that the packet is present in the nodes of Rcheckarray and absent in NRcheckarray
                    nofpa[t]++;
            }
        }
    }
//for(int t=0;t<tat;t++)//used to check the correctness of our program, that is the number of packets at each possible combinations
    //printf("\n%d",nofpa[t]);
    for(int j=0; j<eewcopy[s]; j++)
    {
        bv[j]=0;
        bbv[j]=0;
    }
    for(int g=0; g<eewcopy[s]; g++)
    {
        //printf("\n");//this loop splits the forwarders and its corresponding destination along with the number of packets that has to be forwarded into one array sedes,sepac and seforw
        for(int j=0; j<tat; j++)
            for(int p=0; p<dcounter[j]; p++)
            {
                if(nnodeHavecopy[s][g]==storeoptset[j][p])
                {
                    sedes[g][bv[g]]=storeoptdes[j][p];//this stores the destinations(in general form) of a particular node of FS
                    sepac[g][bv[g]]=nofpa[j];//this stores the number of packets to be forwarded to the particular subset of DS stored in sedes
                    seforw[g][bv[g]]=nnodeHavecopy[s][g];//this stores the forwarder node that we are talking about
                    //printf("\nsedes is %d\n sepac is %d",sedes[g][bv[g]],sepac[g][bv[g]]);
                    bv[g]++;//size of the number of subset of DS to be cover by a forwarder node with its corresponding nofpa
                }
            }
    }
    for(int j=0; j<eewcopy[s]; j++)
    {
        //this loop eliminates the repeated destination subset to be cover by forwarder j, and put 9090 value on it (just for our convenience), similar thing is done for sepac and seforw
        for(int k=0; k<bv[j]; k++)
            for(int l=k+1; l<bv[j]; l++)
            {
                if(sedes[j][k]==sedes[j][l])
                {
                    sepac[j][k]=sepac[j][k]+sepac[j][l];
                    sepac[j][l]=9090;
                    sedes[j][l]=9090;
                }
            }
        for(int k=0; k<bv[j]; k++)
            for(int l=k+1; l<bv[j]; l++)
                if(seforw[j][k]==seforw[j][l])
                    seforw[j][l]=9090;
    }
    for(int j=0; j<eewcopy[s]; j++) //this loop gives us the number of different subset of DS(in general form, not in binary form) that has to be covered by forwarder j
        for(int k=0; k<bv[j]; k++)
            if(sedes[j][k]!=9090)
                bbv[j]++;//bbv shows that how many different subsets of DS has to be covered by forwarding node 'j'
    /*for(int j=0;j<eewcopy[s];j++)
    {   printf("\n");
        for(int k=0;k<bv[j];k++)
        printf("\tseforw is %d",seforw[j][k]);
        printf("\n");
        for(int k=0;k<bv[j];k++)
        printf("\tsedes is %d",sedes[j][k]);
        printf("\n");
        for(int k=0;k<bv[j];k++)
        printf("\tsepac is %d",sepac[j][k]);
    }*/
    for(int i=0; i<N; i++) //is used to compensate the number of packets to be forwarded by the forwarders further to the destination set DS
        packD[i]=0;
    for(int j=0; j<eewcopy[s]; j++)
    {
        for(int t=0; t<bv[j]; t++)
        {
            if(sedes[j][t]<9000)
            {
                int kl=sedes[j][t];
                for(int b=0; b<N; b++)
                    check1[b]=0;
                for(int k=N-1; k>=0; k--)
                {
                    check1[k]=kl%2;
                    kl=kl/2;
                }
                for(int g=N-1; g>=0; g--)
                    if(check1[g]==1)
                        packD[g]=packD[g]+sepac[j][t];
            }
        }
    }
    /*printf("\n Checking for the number of packets in the destinations....");
       for(int i=0;i<N;i++)
        printf("\n For destination node %d, packets are %d",Destlistno[i],packD[i]);
    printf("\n Actual number of packets needed in the destinations are......");
       for(int i=0;i<N;i++)
        printf("\n For destination node %d, packets are %d",Destlistno[i],fpackrqd[i]);*/
    //for(int i=0;i<N;i++)
    //printf("\npackD is %d, fpackrqd is %d",packD[i],fpackrqd[i]);
    int cmpack=0;
    for(int i=0; i<N; i++) //is used to compensate the number of packets to be forwarded by the forwarders further to the destination set DS
        if(packD[i]!=fpackrqd[i])
            cmpack++;
    if(cmpack!=0)
    {
        /*for(int i=0;i<tj;i++)
        {
          printf("\n");
          for(int j=0;j<Rewcopy[s];j++)
          printf("FSD is %d\t",FSD[i][j]);
        }*/
        for(int i=0; i<N; i++)
            for(int j=0; j<pac; j++)
                checkdspacket[i][j]=1;//checkdspacket is used for distributing packets (we will actually modify the status of forwarding nodes based on checkdspacket)
        for(int i=0; i<N; i++)
            for(int j=fpackrqd[i]-1; j>=0; j--)
                checkdspacket[i][j]=0;
        /*printf("\nChecking of checkdspacket");
        for(int i=0;i<N;i++)
        {
            printf("\n");
            for(int j=0;j<pac;j++)
            printf("%d",checkdspacket[i][j]);
        }*/
        int cdj=d;
        int checksdp[10], checkpack[10][1000],checkewcopy[35],sizechecktat[10],ctat,tcp,cm,cmp,cxcheck[10],ck1[40],cfordes[10],cRcheckarray[40][10], CnodeHavecopy[10][10];
        int destkapacket[10][1000],cdestncover,cstoreoptset[40],csw[40],cnofpa[40],NcRcheckarray[40][5],csepac[5][40],cseforw[5][40],sizetcp[5],cbv[10];
        float mincost;
        for(int i=0; i<N; i++)
        {
            checksdp[i]=cdj%2;//stores the destinations in binary form, suppose DS = {12, 13, 14}, then i=0 represents 12, i=1 represents 13, i=2 to 14
            cdj=cdj/2;
        }
        for(int i=0; i<N; i++)
            if(checksdp[i]==1)//check if 's' covers a particular destination or not
            {
                //printf("\nFor destination node %d",Destlistno[i]);
                cdestncover=pow(2,N-1-i);//holds the destination in normal form
                tcp=0;
                for(int j=0; j<Rewcopy[s]; j++) //for each forwarding node of 's' (stored in Rewcopy)
                    if(FSD[i][j]!=99)//if that forwarding node can cover ith destination
                    {
                        CnodeHavecopy[i][tcp]=FSD[i][j];//include it in CnodeHavecopy array
                        for(int l=0; l<pac; l++)
                            checkpack[tcp][l]=ppacket[FSD[i][j]][l];//transfer packets of a forwarding node into checkpack
                        tcp++;
                    }
                checkewcopy[s]=pow(2,tcp);
                ctat=0;
                for(int cz=1; cz<checkewcopy[s]; cz++) //for each possible combination of FS which can cover ith destination
                {
                    //printf("\n");
                    cm=cz;//cmp=-1;
                    for(int p=0; p<tcp; p++)
                        cxcheck[p]=0;
                    for(int r=0; r<tcp; r++)
                    {
                        cxcheck[r]=cm%2;
                        cm=cm/2;
                    }
                    ck1[cm]=0;
                    for(int p=0; p<tcp; p++)
                    {
                        if (cxcheck[p]==1)
                        {
                            cfordes[ck1[cm]]=CnodeHavecopy[i][p];//store those nodes from CnodeHavecopy to cfordes
                            //printf("cfordes is %d\t",cfordes[ck1[cm]]);
                            ck1[cm]++;
                        }
                    }
                    for(int j=0; j<ck1[cm]; j++)
                    {
                        cRcheckarray[ctat][j]=cfordes[j];//cRcheckarray stores the nodes for each possible combination of FS (i.e. a particular ctat)which can cover ith destination
                        //printf("cRcheckarray is %d\t",cRcheckarray[ctat][j]);
                    }
                    sizechecktat[ctat]=ck1[cm];//sizechecktat stores the size of a cRcheckarray
                    ctat++;
                    //cmp++;
                }
                /*printf("\nFor destination node %d, possible combinations of FS which can cover it are....",Destlistno[i]);
                 for(int i1=0;i1<ctat;i1++)
                 {   printf("\n");
                     for(int j1=0;j1<sizechecktat[i1];j1++)
                     printf("%d\t", cRcheckarray[i1][j1]);}*/
                /* for(int i1=0;i1<tcp;i1++)
                  {printf("\n");
                  for(int j1=0;j1<pac;j1++)
                     printf("%d",checkpack[i1][j1]);}*/
                for(int j1=0; j1<pac; j1++)
                    destkapacket[0][j1]=checkdspacket[i][j1];//store the packets of a particular ith destination from checkdspacket[i][j1] to destkapacket array
                /*for(int j1=0;j1<pac;j1++)
                printf("%d",destkapacket[0][j1]);*/
                for(int i1=0; i1<tcp; i1++)
                    for(int j1=0; j1<pac; j1++)
                        if(destkapacket[0][j1]==1)
                            checkpack[i1][j1]=0;//modifying the status of checkpack according to the destkapacket
                for(int i1=0; i1<tcp; i1++) //modifying the status of ppacket according to the forwarding nodes
                    for(int j1=0; j1<pac; j1++)
                        ppacket[CnodeHavecopy[i][i1]][j1]=checkpack[i1][j1];
                /*for(int i1=0;i1<tcp;i1++)
                {printf("\n");
                for(int j1=0;j1<pac;j1++)
                 printf("%d",checkpack[i1][j1]);}*/
                for(int y=0; y<ctat; y++) //for each possible combination of nodes covering ith destination, we are collecting the nodes which provides least cost to the destination in cstoreoptset
                {
                    mincost=99;
                    for(int r=0; r<sizechecktat[y]; r++)
                        if(Routdis[cdestncover][cRcheckarray[y][r]]<mincost)
                        {
                            cstoreoptset[y]=cRcheckarray[y][r];
                            mincost=Routdis[cdestncover][cRcheckarray[y][r]];
                        }
                    //printf("\ncstoreoptset is %d", cstoreoptset[y]);
                }
                for(int t=0; t<ctat; t++)
                {
                    csw[t]=0;
                    cnofpa[t]=0;
                    csepac[i][t]=0;
                }
                for(int t=0; t<ctat; t++) //here we are collecting nodes which are not the part of cRcheckarray, and storing them in NcRcheckarray (as done earlier)
                {
                    for(int k=0; k<tcp; k++)
                    {
                        int flag1=0;
                        for(int m=0; m<sizechecktat[t]; m++)
                        {
                            if(CnodeHavecopy[i][k]==cRcheckarray[t][m])
                                flag1++;
                        }
                        if(flag1==0)
                        {
                            NcRcheckarray[t][csw[t]]=CnodeHavecopy[i][k];
                            //printf("\nNcRcheckarray is %d", NcRcheckarray[t][csw[t]]);
                            csw[t]++;//size of NcRcheckarray
                        }
                    }
                }
                for(int t=0; t<ctat; t++) //distributing packets among the nodes of NcRcheckarray and cRcheckarray
                {
                    for(int pk=0; pk<pac; pk++)
                    {
                        int flag1=0;
                        for(int b=0; b<csw[t]; b++)
                        {
                            if(ppacket[NcRcheckarray[t][b]][pk]!=0)
                                continue;
                            else
                                flag1++;
                        }
                        if(flag1==csw[t])
                        {
                            int flag2=0;
                            for(int i1=0; i1<sizechecktat[t]; i1++)
                            {
                                if(ppacket[cRcheckarray[t][i1]][pk]!=0)
                                    continue;
                                else
                                    flag2++;
                            }
                            if(flag2==0)
                                cnofpa[t]++;
                        }
                    }
                    //printf("\ncnofpa is %d",cnofpa[t]);
                }
                //for(int i1=0;i1<ctat;i1++)
                //printf("\ncstoreoptset=%d, cnofpa=%d",cstoreoptset[i1],cnofpa[i1]);
                for(int g=0; g<tcp; g++)
                {
                    for(int j=0; j<ctat; j++)
                        if(CnodeHavecopy[i][g]==cstoreoptset[j])
                        {
                            csepac[i][g]=csepac[i][g] + cnofpa[j];
                            cseforw[i][g]=CnodeHavecopy[i][g];
                        }
                }
                sizetcp[i]=tcp;
                //printf("\nFor destination node %d",Destlistno[i]);
                //for(int i1=0;i1<sizetcp[i];i1++)
                //printf("\nForwarder chosen is %d, packets to be transmitted = %d",cseforw[i][i1],csepac[i][i1]);
            }
        /*for(int i=0;i<N;i++)
        {
            printf("\nFor destination node %d",Destlistno[i]);
            for(int i1=0;i1<sizetcp[i];i1++)
                 printf("\nForwarder chosen is %d, packets to be transmitted = %d",cseforw[i][i1],csepac[i][i1]);
        }*/
        for(int j=0; j<eewcopy[s]; j++)
            cbv[j]=0;
        for(int j=0; j<eewcopy[s]; j++)
            for(int c1=0; c1<N; c1++)
                for(int i1=0; i1<sizetcp[c1]; i1++)
                    if(seforw[j][0]==cseforw[c1][i1])
                    {
                        sedes[j][cbv[j]] = pow(2,N-1-c1);
                        sepac[j][cbv[j]] = csepac[c1][i1];
                        cbv[j]++;
                    }
        for(int j=0; j<eewcopy[s]; j++)
            bbv[j]=cbv[j];
        /*for(int j=0;j<eewcopy[s];j++)
        {   printf("\n");
        for(int k=0;k<bv[j];k++)
        printf("\tseforw is %d",seforw[j][k]);
        printf("\n");
        for(int k=0;k<bv[j];k++)
        printf("\tsedes is %d",sedes[j][k]);
        printf("\n");
        for(int k=0;k<bv[j];k++)
        printf("\tsepac is %d",sepac[j][k]);
        }*/
    }
    /*for(int j=0;j<eewcopy[s];j++)
    {   printf("\n");
        for(int k=0;k<bv[j];k++)
        printf("\tseforw is %d",seforw[j][k]);
        printf("\n");
        for(int k=0;k<bv[j];k++)
        printf("\tsedes is %d",sedes[j][k]);
        printf("\n");
        for(int k=0;k<bv[j];k++)
        printf("\tsepac is %d",sepac[j][k]);
    }*/
    for(int j=0; j<eewcopy[s]; j++)
    {
        pactotransfer[s][j]=0;
        cdestn[s][j]=0;
        dtn[s][j]=0;
    }
    for(int t=0; t<eewcopy[s]; t++)
    {
        //fflag=0;
        //for(int i=0;i<fza;i++)
        //if(seforw[t][0]==fRnodeHavecopy[s][i] && seforw[t][0]!=0 && sedes[t][0]!=0 && sepac[t][0]!=0)
        //fflag++;
//if(fflag>0)//this is used when the neighboring node is not the part of actual forwarding set
//{   //printf("\nFor forwarder node %d.....",nnodeHavecopy[s][t]);
        er=0;//initialisation to be used
        for(int v=0; v<N; v++)
            tocoverdes[er][v]=0; //finally which destination has to be covered by a forwarding node
        for(int i=0; i<5; i++) //initializing sdp which is used for storing destination, where 'i' shows number of destination to cover and 'j' represents that destination in binary form
            for(int j=0; j<5; j++)
                sdp[i][j]=0;
        for(int j=0; j<bbv[t]; j++) // is used to break the destinations in binary form and act further on it
        {
            dp=sedes[t][j];
            for(int v=0; v<N; v++)
            {
                sdp[er][v]=dp%2;//holds the different destination in binary form which has to be covered by forwarder nnodeHavecopy[t], er shows the number of destinations to be covered by forwarder
                dp=dp/2;
            }
            er++;
        }
        //printf("\n er is %d",er);
        /*for(int i=0;i<er;i++)//printing the different destination in binary form which has to be covered by possible combinations of forwarder nodes
                {printf("\n");
                for(int h=N-1;h>=0;h--)//2 is N-1
                    printf("%d sdp is ",sdp[i][h]);}*/
        for(int i=0; i<er; i++) //er is number of different destns to be covered by possible combination (t=particular tat) of forwarder nodes
            for(int h=0; h<N; h++)
                if(sdp[i][h]==1)
                    tocoverdes[0][h]=1;//holds the actual destinations which has to be covered by possible combination (t=particular tat) of forwarder nodes
        //printf("\n");
        /*for(int i=N-1;i>=0;i--)//instead of 2, use N-1, printing tocoverdes
           printf("\ntocoverdes is %d",tocoverdes[0][i]);*/
        for(int j=0; j<bbv[t]; j++) //give us the number of packets to be forwarded further, where bbv is different subsets of DS to be covered by 'j'th forwarder
            pactotransfer[s][t]=pactotransfer[s][t] + sepac[t][j];
        for(int j=0; j<N; j++) //converting destination to cover from binary to normal form and holding it on cdestn, dtn shows no.of destns to cover
            if( tocoverdes[0][j]==1)
            {
                cdestn[s][t]=cdestn[s][t]+pow(2,j);
                dtn[s][t]++;
            }
        for(int i=0; i<N; i++)
            pktrqd[i]=0;
        for(int i=0; i<dtn[s][t]; i++) //dtn is the number of destinations to cover, finding the no of zeros that has to be present on it (means packet required on the destinations)
            nofzeros[i]=0;
        int kt=dtn[s][t];
        for(int pt=0; pt<N; pt++) //3 to N, we are determining the number of zeros that wud be present in dpackets, holding that on nofzeros
        {
            if(tocoverdes[0][pt]==1)
                kt--;
            for(int v=0; v<er; v++)
                if(tocoverdes[0][pt]==1 && sdp[v][pt]==1)
                {
                    nofzeros[kt]=nofzeros[kt]+sepac[t][v];
                    pktrqd[N-1-pt]=pktrqd[N-1-pt]+sepac[t][v];
                }
        }
        //for(int i=0;i<N;i++)
        //printf("\n pktrqd is %d",pktrqd[i]);
        /*int ckflag=0;int ckcamp=fpackrqd[0];
        for(int i=0;i<dtn[s][t];i++)
           if(fpackrqd[i]!=ckcamp)
           ckflag++;
        if (ckflag!=0)
        {
           for(int i=0;i<dtn[s][t];i++)
           if(nofzeros[i]!=fpackrqd[i])
           nofzeros[i]=fpackrqd[i];
        }*/
        /* for(int i=0;i<dtn[s][t];i++)
           printf("\nfpackrqd in last statement is %d",fpackrqd[i]);
         for(int i=0;i<dtn[s][t];i++)
             printf("\nPackets to be forwarded is %d",nofzeros[i]);*/
        int maxnofzeros=0;
        for(int kt=0; kt<dtn[s][t]; kt++) //printing maxnofzeros among all nofzeros of different destination
            if(maxnofzeros<=nofzeros[kt])
                maxnofzeros=nofzeros[kt];
        //printf("\nmaxnofzeros are %d",maxnofzeros);
        for(int j=0; j<dtn[s][t]; j++) //modifying dpackets, that is already putting required number of 1's which determines that those many packets are already available
            for(int i=0; i<maxnofzeros; i++)
                dspacket[j][i]=0;
        for(int j=0; j<dtn[s][t]; j++)
            for(int i=maxnofzeros-1; i>=nofzeros[j]; i--)
                dspacket[j][i]=1;
        // printf("\n New source is %d",seforw[t][0]);
        selectivesource[t]=seforw[t][0];
        //printf("\nNew source will be: %d",selectivesource[t]);
        selectivepp[t]=maxnofzeros;
        //printf("\nNumber of packets to be transmitted by %d is: %d",selectivesource[t],selectivepp[t]);
        selectivedes[t]=cdestn[s][t];
        //printf("\nDestination to be covered: %d", selectivedes[t]);
        /*printf("\nStatus of dpackets in Fselection are.....");
         for(int j=0;j<dtn[s][t];j++)
         {printf("\n");
           for(int i=0;i<maxnofzeros;i++)
           printf("%d",dspacket[j][i]);
         }*/
        //for(int kt=0;kt<dtn[s][t];kt++)//printing nofzeros, where kt covers particular destination among number of destination dtn
        //printf("\nnofzeros is %d",nofzeros[kt]);
        if(selectivesource[t]!=0 && selectivedes[t]!=0 && selectivepp[t]!=0)
            Txfunction (selectivesource[t],selectivepp[t],selectivedes[t],dspacket,xxcopy,eewcopy,eew1copy,nnodeHavecopy,pktrqd);
//}
    }
//for(int p=0;p<eewcopy[s];p++)
    //Txfunction (selectivesource[p],selectivepp[p],selectivedes[p],dspacket[p],xxcopy,eewcopy,eew1copy,nnodeHavecopy);
}
float randomgeneration(long idum)
{
    int j;
    long k;
    static long idum2=123456789;
    static long iy=0;
    static long iv[NTAB];
    float temp;
    if (idum <= 0)
    {
        //Initialize.
        if (-(idum) < 1)
            idum=1;                          //Be sure to preventidum=0.
        else idum = -(idum);
        idum2=(idum);
        for (j=NTAB+7; j>=0; j--)
        {
            //Load the shue table (after 8 warm-ups).
            k=(idum)/IQ1;
            idum=IA1*(idum-k*IQ1)-k*IR1;
            if (idum < 0)
                idum += IM1;
            if (j < NTAB)
                iv[j] = idum;
        }
        iy=iv[0];
    }
    k=(idum)/IQ1; //Start here when not initializing.
    idum=IA1*(idum-k*IQ1)-k*IR1; //Computeidum=(IA1*idum) % IM1without overflows by Schrage's method.
    if (idum < 0)
        idum += IM1;
    k=idum2/IQ2;
    idum2=IA2*(idum2-k*IQ2)-k*IR2; //Computeidum2=(IA2*idum) % IM2likewise.
    if (idum2 < 0) idum2 += IM2;
    j=iy/NDIV; //Will be in the range0..NTAB-1.
    iy=iv[j]-idum2; //Hereidumis shued, idumandidum2are combined to generate output.
    iv[j] = idum;
    if (iy < 1) iy += IMM1;
    if ((temp=AM*iy) > RNMX) return RNMX; //Because users don't expect endpoint values.
    else return temp;
}
